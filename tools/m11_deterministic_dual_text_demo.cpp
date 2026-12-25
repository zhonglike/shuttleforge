// M11 deterministic report console dual text demo
// (advance28, 2026-12-26): synthetic progress
// reports (8 items, item2/item5 FAILED, workers=1
// serial order vs workers=4 reversed completion
// order -- same terminal table; the real std::thread
// batch is the advance27 demo) through
// render_import_batch_deterministic_report(), then
// render_import_batch_deterministic_dual_text()
// renders full | deterministic side by side at
// column width=100 (total 207), LCS-aligned: common
// lines paired (marked =), live-order progress
// lines full-only and the exclusion marker
// deterministic-only (marked ! against a blank
// column). Flipping the live order moves the full
// column but not the alignment accounting. Probes:
// forged nonzero formal and workers!=1,4 refuse by
// name with no text; the dual footer last line
// carries formal_assets_present=0. Exit 0 with
// M11_DETERMINISTIC_DUAL_TEXT_DEMO_OK, 2 named
// refusal, 3 failed self-check. CPU software layer
// only; real GPU NOT_VERIFIED, carrier 0/4,
// template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m11_deterministic_dual_text_demo.cpp -pthread
//   -o /tmp/m11_deterministic_dual_text_demo
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance28.h"

using namespace wf::milestone;

namespace {

ImportBatchProgressReport make_report(
    bool reverse_terminal = false) {
  ImportBatchProgressReport report;
  std::int64_t done = 0;
  std::int64_t failed = 0;
  for (int i = 0; i < 8; ++i) {
    const std::string id = "item" + std::to_string(i);
    const bool is_failed = i == 2 || i == 5;
    report.terminal_by_item.emplace_back(
        id, is_failed ? "FAILED" : "DONE");
    ImportBatchProgressEvent q;
    q.sequence = i + 1;
    q.item_id = id;
    q.kind = ImportBatchProgressKind::Queued;
    q.schedule_index = i;
    q.completed = -1;
    q.total = 8;
    q.fraction = -1.0;
    q.detail = "priority=" + std::to_string(100 - i);
    report.events.push_back(q);
  }
  std::int64_t seq = 8;
  for (int n = 0; n < 8; ++n) {
    const int i = reverse_terminal ? 7 - n : n;
    const std::string id = "item" + std::to_string(i);
    const bool is_failed = i == 2 || i == 5;
    if (is_failed)
      ++failed;
    else
      ++done;
    ImportBatchProgressEvent e;
    e.sequence = ++seq;
    e.item_id = id;
    e.kind = is_failed ? ImportBatchProgressKind::Failed
                       : ImportBatchProgressKind::Done;
    e.schedule_index = i;
    e.completed = n + 1;
    e.total = 8;
    e.fraction = static_cast<double>(n + 1) / 8.0;
    e.detail = is_failed ? "toy failure " + id : "ok";
    report.events.push_back(e);
  }
  report.event_kind_counts["QUEUED"] = 8;
  report.event_kind_counts["DONE"] = done;
  report.event_kind_counts["FAILED"] = failed;
  return report;
}

int refuse(const std::string& error) {
  std::fprintf(stderr,
               "M11_DETERMINISTIC_DUAL_TEXT_DEMO_FAILED:%s\n",
               error.c_str());
  return 2;
}
int check_failed(const char* what) {
  std::fprintf(
      stderr,
      "M11_DETERMINISTIC_DUAL_TEXT_DEMO_CHECK_FAILED:%s\n",
      what);
  return 3;
}
bool contains(const std::string& hay, const char* needle) {
  return hay.find(needle) != std::string::npos;
}
std::vector<std::string> split_lines(const std::string& s) {
  std::vector<std::string> out;
  std::size_t pos = 0;
  while (pos < s.size()) {
    const std::size_t nl = s.find('\n', pos);
    if (nl == std::string::npos) {
      out.push_back(s.substr(pos));
      break;
    }
    out.push_back(s.substr(pos, nl - pos));
    pos = nl + 1;
  }
  return out;
}

int check_dual(const ImportBatchDeterministicDualText& dual) {
  if (!dual.ok()) return refuse(dual.error);
  if (dual.column_width != 100 || dual.total_width != 207 ||
      !dual.deterministic ||
      dual.formal_assets_present != 0 ||
      dual.deterministic_only_lines != 1 ||
      dual.full_only_lines <= 0 || dual.common_lines <= 0 ||
      dual.common_lines + dual.full_only_lines !=
          dual.full_line_count ||
      dual.common_lines + dual.deterministic_only_lines !=
          dual.deterministic_line_count)
    return check_failed("dual text shape drift");
  const std::vector<std::string> lines =
      split_lines(dual.text);
  if (static_cast<std::int64_t>(lines.size()) !=
      dual.line_count)
    return check_failed("dual line count drift");
  for (const std::string& line : lines)
    if (line.size() != 207)
      return check_failed("dual line not total_width=207");
  if (!contains(lines[0], "M11 DETERMINISTIC DUAL TEXT") ||
      lines[1].rfind("FULL REPORT", 0) != 0 ||
      !contains(lines[1], " | DETERMINISTIC REPORT"))
    return check_failed("dual header drift");
  if (lines.back().rfind("formal_assets_present=0 ", 0) != 0)
    return check_failed("dual footer drift");
  const std::string& paired_footer = lines[lines.size() - 2];
  if (paired_footer.rfind("formal_assets_present=0 ", 0) !=
          0 ||
      !contains(paired_footer,
                " | formal_assets_present=0 ") ||
      paired_footer.compare(paired_footer.size() - 2, 2,
                            " =") != 0)
    return check_failed("paired footer drift");
  bool marker_seen = false;
  for (const std::string& line : lines)
    if (contains(line, "excluded_from_deterministic_hash")) {
      marker_seen = true;
      if (line.rfind(std::string(100, ' ') +
                         " | [2/3 PROGRESS] excluded",
                     0) != 0 ||
          line.compare(line.size() - 2, 2, " !") != 0)
        return check_failed("exclusion marker alignment drift");
    }
  if (!marker_seen)
    return check_failed("exclusion marker missing");
  return 0;
}
}  // namespace

int main(int argc, char** argv) {
  if (argc != 1)
    return refuse(std::string("M11_DEMO_UNEXPECTED_ARG:") +
                  argv[1]);
  const ImportBatchProgressReport serial = make_report();
  const ImportBatchProgressReport reversed = make_report(true);

  const ImportBatchDeterministicDualText dual =
      render_import_batch_deterministic_dual_text(
          {serial, reversed}, {1, 4});
  if (int rc = check_dual(dual)) return rc;
  std::printf("%s", dual.text.c_str());
  for (const std::string& line : dual.lines)
    std::printf("%s\n", line.c_str());

  // Live order flipped: full column moves, alignment
  // accounting does not.
  const ImportBatchDeterministicDualText flipped =
      render_import_batch_deterministic_dual_text(
          {reversed, serial}, {1, 4});
  if (int rc = check_dual(flipped)) return rc;
  if (flipped.text == dual.text ||
      flipped.common_lines != dual.common_lines ||
      flipped.full_only_lines != dual.full_only_lines)
    return check_failed("live-order flip accounting drift");
  std::printf(
      "live_order_flipped=true common_lines=%lld "
      "full_only_lines=%lld deterministic_only_lines=1\n",
      static_cast<long long>(dual.common_lines),
      static_cast<long long>(dual.full_only_lines));

  // Probe 1: forged nonzero formal refuses, no text.
  const ImportBatchDeterministicReport det =
      render_import_batch_deterministic_report(
          {serial, reversed}, {1, 4});
  if (!det.ok()) return refuse(det.error);
  ImportBatchDeterministicReport forged = det;
  forged.formal_assets_present = 1;
  const ImportBatchDeterministicDualText formal_r =
      render_import_batch_deterministic_dual_text(forged);
  if (formal_r.ok() || !formal_r.text.empty() ||
      !contains(formal_r.error,
                "FORMAL_ASSETS_PRESENT:deterministic_"
                "report=1"))
    return check_failed("formal nonzero not refused");
  std::printf("formal_nonzero_refused: %s\n",
              formal_r.error.c_str());
  // Probe 2: workers != 1,4 refuses by name.
  const ImportBatchDeterministicDualText wrong_workers =
      render_import_batch_deterministic_dual_text(
          {serial, serial}, {1, 2});
  if (wrong_workers.ok() || !wrong_workers.text.empty() ||
      !contains(wrong_workers.error, "WORKERS_1_4_REQUIRED"))
    return check_failed("wrong workers not refused");
  std::printf("wrong_workers_refused: %s\n",
              wrong_workers.error.c_str());

  std::printf(
      "M11_DETERMINISTIC_DUAL_TEXT_DEMO_OK items=8 done=6 "
      "failed=2 workers=1,4 deterministic=true "
      "column_width=100 total_width=207 full_lines=%lld "
      "deterministic_lines=%lld common_lines=%lld "
      "full_only_lines=%lld deterministic_only_lines=1 "
      "formal_assets_present=0 "
      "synthetic_progress_reports=true "
      "real_thread_batch=advance27_demo\n",
      static_cast<long long>(dual.full_line_count),
      static_cast<long long>(dual.deterministic_line_count),
      static_cast<long long>(dual.common_lines),
      static_cast<long long>(dual.full_only_lines));
  return 0;
}
