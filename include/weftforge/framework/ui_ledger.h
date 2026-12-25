#pragma once

// WEFTFORGE framework: M7 UI observatory ledger + benchmark
// capture (Q5, adjudicated WF-M7-BATCH1-REVIEW-001:
// mechanism approved, numeric budget NOT approved — collect
// numbers first, threshold adjudicated after benchmark
// evidence). This module therefore sets NO budget: callers
// may supply an observational limit and over-limit frames
// are counted and named, but no value here is a gate.
//
// Categories are metered separately (layout / material /
// text / navigation / compositing) so a future budget can
// be per-category; samples are kept in a bounded ring and
// summarized as P50/P95/max. Benchmark scenes run the real
// headless UI work (anchor layout resolve, material
// validation, focus navigation) at three widget counts and
// record CPU nanoseconds per category. Numbers are
// relative-cost evidence on this VM only — never a GPU or
// low-spec-hardware performance claim. Win32 visible-window
// UI acceptance remains NOT VERIFIED (M6 stage 6 PARTIAL).

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/result.h"

namespace wf::framework {

enum class UiCostCategory : std::uint32_t {
  Layout = 0,
  Material = 1,
  Text = 2,        // text layout lands WF-M7-003; category reserved
  Navigation = 3,
  Compositing = 4, // renderer-side; headless capture records 0, named
};
inline constexpr std::uint32_t kUiCostCategoryCount = 5;
const char* to_string(UiCostCategory category);

struct UiCategoryStats {
  std::uint64_t samples = 0;
  double total_ns = 0;
  double max_ns = 0;
  double mean_ns() const { return samples ? total_ns / samples : 0; }
};

struct UiOverLimitEvent {
  std::uint64_t frame_index = 0;
  UiCostCategory category = UiCostCategory::Layout;
  double observed_ns = 0;
  double limit_ns = 0;  // caller-supplied observational limit
  std::string name;     // e.g. "ui_layout_ns>observational_limit"
};

class UiLedger {
 public:
  static constexpr std::size_t kRingCapacity = 600;  // observatory Q5 window

  // Records one frame's per-category cost. limit_ns <= 0
  // means no observational limit (collect only).
  void record_frame(const std::array<double, kUiCostCategoryCount>& category_ns,
                    double limit_ns);
  std::uint64_t frames() const { return frames_; }
  UiCategoryStats stats(UiCostCategory category) const;
  // Percentile over retained ring samples (0..100).
  double percentile_ns(UiCostCategory category, double pct) const;
  const std::vector<UiOverLimitEvent>& over_limit_events() const { return events_; }
  std::uint64_t over_limit_count(UiCostCategory category) const;
  // Human-readable summary for evidence files. States the
  // no-budget caliber explicitly.
  std::string summary_text() const;

 private:
  std::uint64_t frames_ = 0;
  std::array<UiCategoryStats, kUiCostCategoryCount> stats_{};
  std::array<std::vector<double>, kUiCostCategoryCount> ring_;
  std::array<std::uint64_t, kUiCostCategoryCount> over_{};
  std::vector<UiOverLimitEvent> events_;
};

struct UiBenchmarkScene {
  std::string name;
  std::uint32_t widget_count = 0;
  std::uint32_t frames = 0;
};

// The three Q5 benchmark scenes (small/medium/large HUDs).
std::vector<UiBenchmarkScene> ui_benchmark_scenes();

// Runs one scene headlessly: per frame, resolves anchor
// layouts for every widget (Layout), validates materials
// (Material), performs focus moves (Navigation). Text and
// Compositing record 0 with named absence in the summary —
// never silently presented as measured. Returns the ledger.
Result<UiLedger> run_ui_benchmark(const UiBenchmarkScene& scene);

}  // namespace wf::framework
