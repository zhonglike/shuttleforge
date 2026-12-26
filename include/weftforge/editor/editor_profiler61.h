#pragma once

// Shuttleforge editor step 11 (sixty-first cut,
// 2026-12-26): profiler panel, data layer. Frame
// samples (index, frame time, per-category top-level
// times) and per-category budgets are validated field
// by field; every illegal value is refused by name
// with the frame index / category and the offending
// field, never clamped silently. Category times are
// top-level slices of the frame, so their sum may not
// exceed the frame time. Samples can be imported from
// the existing core profiler (wf::diag::FrameProfiler
// in core/profiler_telemetry.h) through an explicit
// zone-name -> category mapping; an unmapped zone is
// refused by name, and a bulk import is all-or-
// nothing. Statistics (min/avg/p95/max, budget
// overruns) are computed deterministically from the
// stored samples. Header-only; real-window panel
// rendering and real profiler capture NOT_VERIFIED.
// Nothing here samples a running process.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/core/profiler_telemetry.h"

namespace wf::editor::profiler61 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealCaptureVerified = false;
inline constexpr std::size_t kMaxSamples = 65536;
inline constexpr std::size_t kMaxCategoriesPerFrame = 16;
inline constexpr double kMaxFrameMs = 10000.0;
inline constexpr double kMaxBudgetMs = 1000.0;
// Category slices may exceed the frame time by this
// much (timer rounding) before it is a refusal.
inline constexpr double kCategorySumToleranceMs = 0.001;

enum class Category {
  Cpu,
  Gpu,
  Render,
  Physics,
  Audio,
  Script,
  Ui,
  Io,
  Other,
};

inline constexpr std::size_t kCategoryCount = 9;

inline const char* category_name(Category category) {
  switch (category) {
    case Category::Cpu: return "cpu";
    case Category::Gpu: return "gpu";
    case Category::Render: return "render";
    case Category::Physics: return "physics";
    case Category::Audio: return "audio";
    case Category::Script: return "script";
    case Category::Ui: return "ui";
    case Category::Io: return "io";
    case Category::Other: return "other";
  }
  return "?";
}

struct CategorySample {
  Category category = Category::Other;
  double ms = 0.0;
  bool operator==(const CategorySample& o) const {
    return category == o.category && ms == o.ms;
  }
};

struct FrameSample {
  std::uint64_t index = 0;
  double frame_ms = 0.0;
  std::vector<CategorySample> categories;
  const CategorySample* find_category(Category category) const {
    for (const CategorySample& entry : categories)
      if (entry.category == category) return &entry;
    return nullptr;
  }
  bool operator==(const FrameSample& o) const {
    return index == o.index && frame_ms == o.frame_ms &&
           categories == o.categories;
  }
};

struct CategoryBudget {
  Category category = Category::Other;
  double budget_ms = 0.0;
  bool operator==(const CategoryBudget& o) const {
    return category == o.category && budget_ms == o.budget_ms;
  }
};

struct ProfilerPanel {
  std::vector<FrameSample> samples;
  std::vector<CategoryBudget> budgets;
  // Whole-frame budget; 0 means unset.
  double frame_budget_ms = 0.0;
  const CategoryBudget* find_budget(Category category) const {
    for (const CategoryBudget& budget : budgets)
      if (budget.category == category) return &budget;
    return nullptr;
  }
  bool operator==(const ProfilerPanel& o) const {
    return samples == o.samples && budgets == o.budgets &&
           frame_budget_ms == o.frame_budget_ms;
  }
};

namespace detail {
inline std::string num(double v) {
  char buf[40];
  std::snprintf(buf, sizeof(buf), "%.6g", v);
  return buf;
}
inline std::string check_ms(double value, double max_value,
                            const std::string& where,
                            const char* error,
                            const char* field) {
  if (!std::isfinite(value))
    return std::string(error) + "NotFinite:" + where +
           ":field=" + field;
  if (value < 0.0 || value > max_value)
    return std::string(error) + "OutOfRange:" + where +
           ":field=" + field + ":value=" + num(value) +
           ":range=0.." + num(max_value);
  return "";
}
// Nearest-rank-free linear percentile, same convention
// as wf::diag::percentile_sorted. Input must be sorted
// and non-empty.
inline double percentile(const std::vector<double>& sorted,
                        double q) {
  return wf::diag::percentile_sorted(sorted, q);
}
}  // namespace detail

inline std::string validate_sample(const FrameSample& sample) {
  const std::string where =
      "frame=" + std::to_string(sample.index);
  std::string err = detail::check_ms(
      sample.frame_ms, kMaxFrameMs, where,
      "ProfilerFrameTime", "frame_ms");
  if (!err.empty()) return err;
  if (sample.categories.size() > kMaxCategoriesPerFrame)
    return "ProfilerCategoryCountInvalid:" + where +
           ":count=" +
           std::to_string(sample.categories.size()) +
           ":max=" + std::to_string(kMaxCategoriesPerFrame);
  double sum = 0.0;
  for (std::size_t i = 0; i < sample.categories.size(); ++i) {
    const CategorySample& entry = sample.categories[i];
    const std::string cat_where =
        where + ":category=" + category_name(entry.category);
    err = detail::check_ms(entry.ms, kMaxFrameMs, cat_where,
                           "ProfilerCategoryTime", "ms");
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < sample.categories.size();
         ++j)
      if (sample.categories[j].category == entry.category)
        return "ProfilerCategoryDuplicate:" + cat_where;
    sum += entry.ms;
  }
  if (sum > sample.frame_ms + kCategorySumToleranceMs)
    return "ProfilerCategorySumExceedsFrame:" + where +
           ":category_sum_ms=" + detail::num(sum) +
           ":frame_ms=" + detail::num(sample.frame_ms);
  return "";
}

inline std::string validate_budget(const CategoryBudget& budget) {
  const std::string where =
      std::string("category=") + category_name(budget.category);
  if (!std::isfinite(budget.budget_ms))
    return "ProfilerBudgetNotFinite:" + where;
  if (budget.budget_ms <= 0.0 ||
      budget.budget_ms > kMaxBudgetMs)
    return "ProfilerBudgetOutOfRange:" + where +
           ":budget_ms=" + detail::num(budget.budget_ms) +
           ":range=(0.." + detail::num(kMaxBudgetMs) + "]";
  return "";
}

// Whole-panel validation: caps, every sample and
// budget, duplicate budget categories, frame indices
// strictly increasing (capture order), frame budget.
inline std::string validate_panel(const ProfilerPanel& panel) {
  if (panel.samples.size() > kMaxSamples)
    return "ProfilerSampleCountInvalid:count=" +
           std::to_string(panel.samples.size()) + ":max=" +
           std::to_string(kMaxSamples);
  if (!std::isfinite(panel.frame_budget_ms))
    return "ProfilerFrameBudgetNotFinite";
  if (panel.frame_budget_ms < 0.0 ||
      panel.frame_budget_ms > kMaxBudgetMs)
    return "ProfilerFrameBudgetOutOfRange:frame_budget_ms=" +
           detail::num(panel.frame_budget_ms) + ":range=0.." +
           detail::num(kMaxBudgetMs);
  for (std::size_t i = 0; i < panel.budgets.size(); ++i) {
    const std::string err = validate_budget(panel.budgets[i]);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.budgets.size(); ++j)
      if (panel.budgets[j].category ==
          panel.budgets[i].category)
        return std::string("ProfilerBudgetDuplicate:category=") +
               category_name(panel.budgets[i].category);
  }
  for (std::size_t i = 0; i < panel.samples.size(); ++i) {
    const std::string err = validate_sample(panel.samples[i]);
    if (!err.empty()) return err;
    if (i > 0 &&
        panel.samples[i].index <= panel.samples[i - 1].index)
      return "ProfilerFrameIndexNotIncreasing:frame=" +
             std::to_string(panel.samples[i].index) +
             ":previous=" +
             std::to_string(panel.samples[i - 1].index);
  }
  return "";
}

// Transactional mutations: validate the would-be panel
// first; on refusal the document is left untouched.
inline std::string add_sample(ProfilerPanel* panel,
                              const FrameSample& sample) {
  ProfilerPanel next = *panel;
  next.samples.push_back(sample);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
// Sets or replaces the budget for one category.
inline std::string set_budget(ProfilerPanel* panel,
                              const CategoryBudget& budget) {
  ProfilerPanel next = *panel;
  bool replaced = false;
  for (CategoryBudget& entry : next.budgets)
    if (entry.category == budget.category) {
      entry = budget;
      replaced = true;
    }
  if (!replaced) next.budgets.push_back(budget);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_budget(ProfilerPanel* panel,
                                 Category category) {
  if (panel->find_budget(category) == nullptr)
    return std::string("ProfilerBudgetUnknown:category=") +
           category_name(category);
  ProfilerPanel next = *panel;
  std::vector<CategoryBudget> kept;
  for (const CategoryBudget& budget : next.budgets)
    if (budget.category != category) kept.push_back(budget);
  next.budgets = kept;
  *panel = next;
  return "";
}
inline std::string set_frame_budget(ProfilerPanel* panel,
                                    double frame_budget_ms) {
  ProfilerPanel next = *panel;
  next.frame_budget_ms = frame_budget_ms;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline void clear_samples(ProfilerPanel* panel) {
  panel->samples.clear();
}

// ---- import from the core profiler -----------------------------

using ZoneCategoryMap =
    std::vector<std::pair<std::string, Category>>;

struct ImportResult {
  std::string error;
  FrameSample sample;
  bool ok() const { return error.empty(); }
};

// Convert one wf::diag::FrameSummary into a panel
// sample. Zone totals sharing a category are summed.
// A zone with no mapping entry is refused by name
// (never silently bucketed), as is a duplicate or
// empty mapping entry.
inline ImportResult import_frame_summary(
    const wf::diag::FrameSummary& summary,
    const ZoneCategoryMap& mapping) {
  ImportResult result;
  for (std::size_t i = 0; i < mapping.size(); ++i) {
    if (mapping[i].first.empty()) {
      result.error = "ProfilerZoneMappingInvalid:zone=";
      return result;
    }
    for (std::size_t j = i + 1; j < mapping.size(); ++j)
      if (mapping[j].first == mapping[i].first) {
        result.error = "ProfilerZoneMappingDuplicate:zone=" +
                       mapping[i].first;
        return result;
      }
  }
  FrameSample sample;
  sample.index = summary.index;
  sample.frame_ms = summary.frame_ms;
  for (const auto& [zone, total_ms] : summary.zone_total_ms) {
    const Category* mapped = nullptr;
    for (const auto& [name, category] : mapping)
      if (name == zone) mapped = &category;
    if (mapped == nullptr) {
      result.error = "ProfilerZoneUnmapped:frame=" +
                     std::to_string(summary.index) +
                     ":zone=" + zone;
      return result;
    }
    bool merged = false;
    for (CategorySample& entry : sample.categories)
      if (entry.category == *mapped) {
        entry.ms += total_ms;
        merged = true;
      }
    if (!merged)
      sample.categories.push_back(
          CategorySample{*mapped, total_ms});
  }
  std::sort(sample.categories.begin(), sample.categories.end(),
            [](const CategorySample& a, const CategorySample& b) {
              return static_cast<int>(a.category) <
                     static_cast<int>(b.category);
            });
  result.error = validate_sample(sample);
  if (result.error.empty()) result.sample = sample;
  return result;
}

// Import every retained frame of a core profiler.
// All-or-nothing: on any refusal the panel is left
// untouched. Returns the number imported via
// imported_count when non-null.
inline std::string import_profiler(
    ProfilerPanel* panel, const wf::diag::FrameProfiler& profiler,
    const ZoneCategoryMap& mapping,
    std::size_t* imported_count = nullptr) {
  ProfilerPanel next = *panel;
  for (const wf::diag::FrameSummary& summary :
       profiler.frames()) {
    const ImportResult imported =
        import_frame_summary(summary, mapping);
    if (!imported.ok()) return imported.error;
    next.samples.push_back(imported.sample);
  }
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  if (imported_count != nullptr)
    *imported_count = profiler.frames().size();
  *panel = next;
  return "";
}

// ---- statistics -------------------------------------------------

struct CategoryStats {
  Category category = Category::Other;
  // Frames where the category was present; absent
  // frames do not count as zero.
  std::size_t frames_present = 0;
  double min_ms = 0.0;
  double avg_ms = 0.0;
  double p95_ms = 0.0;
  double max_ms = 0.0;
  // Mean share of frame time over present frames,
  // 0..1 (0 when frame times are all zero).
  double mean_share = 0.0;
  // Budget for the category, or -1 when unset.
  double budget_ms = -1.0;
  // p95 exceeds the budget (only when a budget is set).
  bool over_budget = false;
};

// One row per category present in any sample, in
// Category enum order. Assumes a valid panel; invalid
// samples still produce rows but the numbers are only
// as good as the input.
inline std::vector<CategoryStats> category_stats(
    const ProfilerPanel& panel) {
  std::vector<CategoryStats> out;
  for (std::size_t c = 0; c < kCategoryCount; ++c) {
    const Category category = static_cast<Category>(c);
    std::vector<double> values;
    double share_sum = 0.0;
    std::size_t share_frames = 0;
    for (const FrameSample& sample : panel.samples) {
      const CategorySample* entry =
          sample.find_category(category);
      if (entry == nullptr) continue;
      values.push_back(entry->ms);
      if (sample.frame_ms > 0.0) {
        share_sum += entry->ms / sample.frame_ms;
        ++share_frames;
      }
    }
    if (values.empty()) continue;
    std::sort(values.begin(), values.end());
    CategoryStats stats;
    stats.category = category;
    stats.frames_present = values.size();
    stats.min_ms = values.front();
    stats.max_ms = values.back();
    double sum = 0.0;
    for (double value : values) sum += value;
    stats.avg_ms = sum / static_cast<double>(values.size());
    stats.p95_ms = detail::percentile(values, 0.95);
    if (share_frames > 0)
      stats.mean_share =
          share_sum / static_cast<double>(share_frames);
    const CategoryBudget* budget = panel.find_budget(category);
    if (budget != nullptr) {
      stats.budget_ms = budget->budget_ms;
      stats.over_budget = stats.p95_ms > budget->budget_ms;
    }
    out.push_back(stats);
  }
  return out;
}

struct FrameStats {
  std::size_t frames = 0;
  double min_ms = 0.0;
  double avg_ms = 0.0;
  double p50_ms = 0.0;
  double p95_ms = 0.0;
  double p99_ms = 0.0;
  double max_ms = 0.0;
  std::uint64_t worst_frame_index = 0;
};

inline FrameStats frame_stats(const ProfilerPanel& panel) {
  FrameStats stats;
  stats.frames = panel.samples.size();
  if (panel.samples.empty()) return stats;
  std::vector<double> values;
  values.reserve(panel.samples.size());
  double sum = 0.0;
  for (const FrameSample& sample : panel.samples) {
    values.push_back(sample.frame_ms);
    sum += sample.frame_ms;
    if (sample.frame_ms >= stats.max_ms) {
      stats.max_ms = sample.frame_ms;
      stats.worst_frame_index = sample.index;
    }
  }
  std::sort(values.begin(), values.end());
  stats.min_ms = values.front();
  stats.avg_ms = sum / static_cast<double>(values.size());
  stats.p50_ms = detail::percentile(values, 0.50);
  stats.p95_ms = detail::percentile(values, 0.95);
  stats.p99_ms = detail::percentile(values, 0.99);
  return stats;
}

struct BudgetReport {
  // Categories whose p95 exceeds their budget, in
  // Category enum order.
  std::vector<Category> over_budget_categories;
  // Frames over the whole-frame budget (0 when unset).
  std::size_t frames_over_frame_budget = 0;
  // Per-category frame counts over that category's
  // budget, only for budgeted categories present.
  std::vector<std::pair<Category, std::size_t>>
      frames_over_category_budget;
  bool any_overrun() const {
    return !over_budget_categories.empty() ||
           frames_over_frame_budget > 0;
  }
};

inline BudgetReport budget_report(const ProfilerPanel& panel) {
  BudgetReport report;
  for (const CategoryStats& stats : category_stats(panel))
    if (stats.over_budget)
      report.over_budget_categories.push_back(stats.category);
  if (panel.frame_budget_ms > 0.0)
    for (const FrameSample& sample : panel.samples)
      if (sample.frame_ms > panel.frame_budget_ms)
        ++report.frames_over_frame_budget;
  for (std::size_t c = 0; c < kCategoryCount; ++c) {
    const Category category = static_cast<Category>(c);
    const CategoryBudget* budget = panel.find_budget(category);
    if (budget == nullptr) continue;
    std::size_t over = 0;
    bool present = false;
    for (const FrameSample& sample : panel.samples) {
      const CategorySample* entry =
          sample.find_category(category);
      if (entry == nullptr) continue;
      present = true;
      if (entry->ms > budget->budget_ms) ++over;
    }
    if (present)
      report.frames_over_category_budget.push_back(
          {category, over});
  }
  return report;
}

inline std::string describe_panel(const ProfilerPanel& panel) {
  const BudgetReport report = budget_report(panel);
  return "ProfilerPanel samples=" +
         std::to_string(panel.samples.size()) +
         " budgets=" + std::to_string(panel.budgets.size()) +
         " over_budget_categories=" +
         std::to_string(report.over_budget_categories.size()) +
         " frames_over_frame_budget=" +
         std::to_string(report.frames_over_frame_budget) +
         " real_window=NOT_VERIFIED"
         " real_capture=NOT_VERIFIED";
}

}  // namespace wf::editor::profiler61
