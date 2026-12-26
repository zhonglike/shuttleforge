#include "weftforge/framework/ui_ledger.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>

#include "weftforge/framework/ui_foundation.h"

namespace wf::framework {

const char* to_string(UiCostCategory category) {
  switch (category) {
    case UiCostCategory::Layout: return "layout";
    case UiCostCategory::Material: return "material";
    case UiCostCategory::Text: return "text";
    case UiCostCategory::Navigation: return "navigation";
    case UiCostCategory::Compositing: return "compositing";
  }
  return "unknown";
}

void UiLedger::record_frame(
    const std::array<double, kUiCostCategoryCount>& category_ns, double limit_ns) {
  for (std::uint32_t i = 0; i < kUiCostCategoryCount; ++i) {
    const double ns = category_ns[i];
    UiCategoryStats& s = stats_[i];
    s.samples += 1;
    s.total_ns += ns;
    s.max_ns = std::max(s.max_ns, ns);
    std::vector<double>& ring = ring_[i];
    if (ring.size() < kRingCapacity) {
      ring.push_back(ns);
    } else {
      ring[frames_ % kRingCapacity] = ns;
    }
    if (limit_ns > 0 && ns > limit_ns) {
      over_[i] += 1;
      UiOverLimitEvent event;
      event.frame_index = frames_;
      event.category = static_cast<UiCostCategory>(i);
      event.observed_ns = ns;
      event.limit_ns = limit_ns;
      event.name = std::string("ui_") + to_string(event.category) +
                   "_ns>observational_limit";
      if (events_.size() < 1024) events_.push_back(std::move(event));
    }
  }
  frames_ += 1;
}

UiCategoryStats UiLedger::stats(UiCostCategory category) const {
  return stats_[static_cast<std::uint32_t>(category)];
}

double UiLedger::percentile_ns(UiCostCategory category, double pct) const {
  const std::vector<double>& ring = ring_[static_cast<std::uint32_t>(category)];
  if (ring.empty()) return 0;
  std::vector<double> sorted = ring;
  std::sort(sorted.begin(), sorted.end());
  const double rank = std::clamp(pct, 0.0, 100.0) / 100.0 *
                      static_cast<double>(sorted.size() - 1);
  const std::size_t lo = static_cast<std::size_t>(std::floor(rank));
  const std::size_t hi = static_cast<std::size_t>(std::ceil(rank));
  if (lo == hi) return sorted[lo];
  const double frac = rank - static_cast<double>(lo);
  return sorted[lo] * (1.0 - frac) + sorted[hi] * frac;
}

std::uint64_t UiLedger::over_limit_count(UiCostCategory category) const {
  return over_[static_cast<std::uint32_t>(category)];
}

std::string UiLedger::summary_text() const {
  std::string out =
      "ui_ledger frames=" + std::to_string(frames_) +
      " budget=NOT_SET (Q5: collect first, threshold adjudicated later)\n";
  char line[256];
  for (std::uint32_t i = 0; i < kUiCostCategoryCount; ++i) {
    const UiCostCategory category = static_cast<UiCostCategory>(i);
    const UiCategoryStats s = stats(category);
    std::snprintf(line, sizeof(line),
                  "  %-11s samples=%llu mean_ns=%.0f p50_ns=%.0f p95_ns=%.0f "
                  "max_ns=%.0f over_observational_limit=%llu\n",
                  to_string(category),
                  static_cast<unsigned long long>(s.samples), s.mean_ns(),
                  percentile_ns(category, 50), percentile_ns(category, 95),
                  s.max_ns,
                  static_cast<unsigned long long>(over_limit_count(category)));
    out += line;
  }
  out += "  note: text category reserved (WF-M7-003 not landed); "
         "compositing is renderer-side, headless capture records 0 "
         "(named absence, not measured zero cost)\n";
  return out;
}

std::vector<UiBenchmarkScene> ui_benchmark_scenes() {
  return {{"ui_bench_small_hud", 24, 120},
          {"ui_bench_medium_menu", 160, 120},
          {"ui_bench_large_inventory", 640, 120}};
}

namespace {
double elapsed_ns(std::chrono::steady_clock::time_point begin,
                  std::chrono::steady_clock::time_point end) {
  return static_cast<double>(
      std::chrono::duration_cast<std::chrono::nanoseconds>(end - begin).count());
}
}  // namespace

Result<UiLedger> run_ui_benchmark(const UiBenchmarkScene& scene) {
  if (scene.widget_count == 0 || scene.frames == 0) {
    return make_error(ErrorCode::InvalidArgument,
                      "ui benchmark scene needs widgets and frames");
  }
  // Deterministic widget set: grid of anchored panels with
  // rotating material kinds, all focusable.
  struct Widget {
    UiAnchorLayout layout;
    UiMaterial material;
  };
  std::vector<Widget> widgets;
  widgets.reserve(scene.widget_count);
  UiFocusNavigator navigator;
  const std::uint32_t cols = 16;
  for (std::uint32_t i = 0; i < scene.widget_count; ++i) {
    Widget w;
    const float fx = static_cast<float>(i % cols) / cols;
    const float fy = static_cast<float>(i / cols) / cols;
    w.layout.anchor_min_x = fx;
    w.layout.anchor_min_y = fy;
    w.layout.anchor_max_x = fx;
    w.layout.anchor_max_y = fy;
    w.layout.offset_max_x = 96;
    w.layout.offset_max_y = 32;
    w.layout.min_w = 48;
    w.layout.min_h = 20;
    w.material.kind = static_cast<UiMaterialKind>(i % 4);
    w.material.opacity = w.material.kind == UiMaterialKind::Glass ? 0.6f : 1.0f;
    w.material.blur_radius_px = w.material.kind == UiMaterialKind::Glass ? 12.0f : 0.0f;
    w.material.corner_radius_px = 6;
    widgets.push_back(w);
    UiRect rect{fx * 1920.0f, fy * 1080.0f, 96, 32};
    Status added = navigator.add_item({"w" + std::to_string(i), rect, true});
    if (!added.ok()) return added.error();
  }
  Status focused = navigator.set_focus("w0");
  if (!focused.ok()) return focused.error();

  const UiRect parent{0, 0, 1920, 1080};
  UiLedger ledger;
  volatile double sink = 0;
  for (std::uint32_t frame = 0; frame < scene.frames; ++frame) {
    std::array<double, kUiCostCategoryCount> costs{};
    auto t0 = std::chrono::steady_clock::now();
    for (const Widget& w : widgets) {
      auto rect = resolve_anchor_layout(parent, w.layout, 1.0f);
      if (rect.ok()) sink += rect.value().w;
    }
    auto t1 = std::chrono::steady_clock::now();
    for (const Widget& w : widgets) {
      std::string warning;
      Status valid = validate_ui_material(w.material, &warning);
      sink += valid.ok() ? 1 : 0;
    }
    auto t2 = std::chrono::steady_clock::now();
    for (int move = 0; move < 8; ++move) {
      sink += static_cast<double>(
          navigator.move(move % 2 ? UiNavDirection::Right : UiNavDirection::Down)
              .size());
    }
    auto t3 = std::chrono::steady_clock::now();
    costs[static_cast<std::uint32_t>(UiCostCategory::Layout)] = elapsed_ns(t0, t1);
    costs[static_cast<std::uint32_t>(UiCostCategory::Material)] = elapsed_ns(t1, t2);
    costs[static_cast<std::uint32_t>(UiCostCategory::Navigation)] =
        elapsed_ns(t2, t3);
    ledger.record_frame(costs, /*limit_ns=*/0);  // collect only, no budget
  }
  (void)sink;
  return ledger;
}

}  // namespace wf::framework
