#pragma once

// Shuttleforge editor step 7 (fifty-seventh cut,
// 2026-12-26): terrain brush, data layer. Owns a height
// grid plus per-cell layer weights and applies brush
// strokes deterministically: height raise / lower /
// smooth / flatten, weight painting with per-cell
// renormalisation, linear / smooth / constant falloff,
// radius and strength validation by name, an undo/redo
// stack that restores the exact pre-stroke values, and
// an out-of-bounds / height-clamp report on every
// stroke. Header-only; real-window brush cursor, mouse
// input and real GPU terrain NOT_VERIFIED. The 139th
// cut added apply_stroke_weighted (caller weight
// function over normalised distance) under the same
// accounting; apply_stroke delegates to it.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace wf::editor::terrain57 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealMouseVerified = false;
inline constexpr bool kRealGpuVerified = false;
inline constexpr double kMaxRadiusCells = 256.0;
inline constexpr double kMaxStrength = 100.0;
inline constexpr std::size_t kMaxGridCells = 1u << 22;
inline constexpr std::size_t kMaxLayers = 16;

enum class BrushMode { Raise, Lower, Smooth, Flatten, PaintWeight };
enum class FalloffCurve { Linear, Smooth, Constant };

inline const char* brush_mode_name(BrushMode m) {
  switch (m) {
    case BrushMode::Raise: return "raise";
    case BrushMode::Lower: return "lower";
    case BrushMode::Smooth: return "smooth";
    case BrushMode::Flatten: return "flatten";
    case BrushMode::PaintWeight: return "paint_weight";
  }
  return "?";
}
inline const char* falloff_name(FalloffCurve c) {
  switch (c) {
    case FalloffCurve::Linear: return "linear";
    case FalloffCurve::Smooth: return "smooth";
    case FalloffCurve::Constant: return "constant";
  }
  return "?";
}

// Falloff weight for normalised distance t = dist/radius.
// t <= 0 -> 1, t >= 1 -> 0 (constant stays 1 inside and
// drops to 0 at the rim). Non-finite t yields 0.
inline double falloff_weight(FalloffCurve curve, double t) {
  if (!std::isfinite(t)) return 0.0;
  if (t <= 0.0) return 1.0;
  if (t >= 1.0) return 0.0;
  switch (curve) {
    case FalloffCurve::Linear: return 1.0 - t;
    case FalloffCurve::Smooth: {
      const double s = 1.0 - t;
      return s * s * (3.0 - 2.0 * s);
    }
    case FalloffCurve::Constant: return 1.0;
  }
  return 0.0;
}

struct BrushSettings {
  BrushMode mode = BrushMode::Raise;
  FalloffCurve falloff = FalloffCurve::Smooth;
  double radius_cells = 4.0;  // (0, kMaxRadiusCells]
  double strength = 1.0;      // (0, kMaxStrength]; smooth /
                              // paint clamp the blend to 1
  double flatten_height = 0.0;  // Flatten mode target
  std::size_t target_layer = 0;  // PaintWeight mode layer
};

struct StrokeResult {
  std::string error;
  std::size_t affected_cells = 0;       // inside grid, w > 0
  std::size_t out_of_bounds_cells = 0;  // footprint outside
  std::size_t height_clamped_cells = 0;
  bool ok() const { return error.empty(); }
};

struct UndoResult {
  std::string error;
  std::size_t restored_cells = 0;
  bool ok() const { return error.empty(); }
};

class TerrainBrushDoc {
 public:
  // (Re)initialise the grid. Heights start at 0, layer 0
  // weight 1 everywhere. Refusals leave the doc untouched.
  std::string init(std::size_t width, std::size_t height,
                   std::size_t layers, double min_height = -1000.0,
                   double max_height = 1000.0) {
    if (width == 0 || height == 0)
      return "TerrainBrushGridSizeInvalid:width=" +
             std::to_string(width) +
             ":height=" + std::to_string(height);
    if (width > kMaxGridCells / height)
      return "TerrainBrushGridTooLarge:cells=" +
             std::to_string(width) + "x" + std::to_string(height);
    if (layers == 0 || layers > kMaxLayers)
      return "TerrainBrushLayerCountInvalid:layers=" +
             std::to_string(layers);
    if (!std::isfinite(min_height) || !std::isfinite(max_height) ||
        !(min_height < max_height))
      return "TerrainBrushHeightRangeInvalid";
    width_ = width;
    height_ = height;
    layers_ = layers;
    min_height_ = min_height;
    max_height_ = max_height;
    heights_.assign(width * height, 0.0);
    weights_.assign(width * height * layers, 0.0);
    for (std::size_t i = 0; i < width * height; ++i)
      weights_[i * layers] = 1.0;
    undo_stack_.clear();
    redo_stack_.clear();
    ++revision_;
    return "";
  }

  bool initialized() const { return width_ != 0; }
  std::size_t width() const { return width_; }
  std::size_t height() const { return height_; }
  std::size_t layers() const { return layers_; }
  std::uint64_t revision() const { return revision_; }
  std::size_t undo_depth() const { return undo_stack_.size(); }
  std::size_t redo_depth() const { return redo_stack_.size(); }

  // Out-of-range reads report through the error string;
  // the value is 0 when error is non-empty.
  double height_at(std::size_t x, std::size_t y,
                   std::string* error = nullptr) const {
    if (!inside(x, y)) {
      if (error) *error = cell_error(x, y);
      return 0.0;
    }
    if (error) error->clear();
    return heights_[y * width_ + x];
  }
  double weight_at(std::size_t x, std::size_t y, std::size_t layer,
                   std::string* error = nullptr) const {
    if (!inside(x, y)) {
      if (error) *error = cell_error(x, y);
      return 0.0;
    }
    if (layer >= layers_) {
      if (error) *error = layer_error(layer);
      return 0.0;
    }
    if (error) error->clear();
    return weights_[(y * width_ + x) * layers_ + layer];
  }
  std::vector<double> cell_weights(std::size_t x,
                                   std::size_t y) const {
    std::vector<double> out;
    if (!inside(x, y)) return out;
    const std::size_t base = (y * width_ + x) * layers_;
    for (std::size_t l = 0; l < layers_; ++l)
      out.push_back(weights_[base + l]);
    return out;
  }

  // Direct setup edits (not undoable strokes).
  std::string set_height_at(std::size_t x, std::size_t y,
                            double value) {
    if (!inside(x, y)) return cell_error(x, y);
    if (!std::isfinite(value))
      return "TerrainBrushHeightNotFinite";
    if (value < min_height_ || value > max_height_)
      return "TerrainBrushHeightOutOfRange:value=" +
             std::to_string(value);
    heights_[y * width_ + x] = value;
    ++revision_;
    return "";
  }
  // Weights are validated then normalised to sum 1.
  std::string set_cell_weights(std::size_t x, std::size_t y,
                               std::vector<double> weights) {
    if (!inside(x, y)) return cell_error(x, y);
    if (weights.size() != layers_)
      return "TerrainBrushWeightCountMismatch:expected=" +
             std::to_string(layers_) +
             ":got=" + std::to_string(weights.size());
    double sum = 0.0;
    for (double w : weights) {
      if (!std::isfinite(w) || w < 0.0)
        return "TerrainBrushWeightInvalid";
      sum += w;
    }
    if (!(sum > 0.0)) return "TerrainBrushWeightSumZero";
    const std::size_t base = (y * width_ + x) * layers_;
    for (std::size_t l = 0; l < layers_; ++l)
      weights_[base + l] = weights[l] / sum;
    ++revision_;
    return "";
  }

  static std::string validate_settings(const BrushSettings& s,
                                       std::size_t layers) {
    if (!std::isfinite(s.radius_cells) ||
        !(s.radius_cells > 0.0) ||
        s.radius_cells > kMaxRadiusCells)
      return "TerrainBrushRadiusInvalid:radius=" +
             std::to_string(s.radius_cells);
    if (!std::isfinite(s.strength) || !(s.strength > 0.0) ||
        s.strength > kMaxStrength)
      return "TerrainBrushStrengthInvalid:strength=" +
             std::to_string(s.strength);
    if (s.mode == BrushMode::Flatten &&
        !std::isfinite(s.flatten_height))
      return "TerrainBrushFlattenHeightNotFinite";
    if (s.mode == BrushMode::PaintWeight &&
        s.target_layer >= layers)
      return "TerrainBrushLayerOutOfRange:layer=" +
             std::to_string(s.target_layer) +
             ":layers=" + std::to_string(layers);
    return "";
  }

  // Apply one stroke centred at (cx, cy) in cell units.
  // The footprint may hang off the grid: those cells are
  // counted in out_of_bounds_cells, never written. A
  // centre wholly outside still succeeds with zero
  // affected cells and pushes no undo entry.
  StrokeResult apply_stroke(double cx, double cy,
                            const BrushSettings& s) {
    const FalloffCurve falloff = s.falloff;
    return apply_stroke_weighted(
        cx, cy, s, [falloff](double t) {
          return falloff_weight(falloff, t);
        });
  }

  // Weighted variant (139th cut): weight_at_t maps
  // normalised distance t = dist/radius to the
  // per-cell weight, replacing the plain falloff
  // (the strength curve composes falloff * curve
  // there). Everything else -- footprint bounds,
  // out-of-bounds counting, height clamping,
  // exact undo/redo snapshots -- is the identical
  // code path. A non-positive or non-finite weight
  // skips the cell; an empty function refuses by
  // name before any cell is touched.
  StrokeResult apply_stroke_weighted(
      double cx, double cy, const BrushSettings& s,
      const std::function<double(double)>& weight_at_t) {
    StrokeResult out;
    if (!weight_at_t) {
      out.error = "TerrainBrushWeightFunctionEmpty";
      return out;
    }
    if (!initialized()) {
      out.error = "TerrainBrushGridNotInitialized";
      return out;
    }
    if (!std::isfinite(cx) || !std::isfinite(cy)) {
      out.error = "TerrainBrushCenterNotFinite";
      return out;
    }
    out.error = validate_settings(s, layers_);
    if (!out.error.empty()) return out;

    const double r = s.radius_cells;
    const long long x0 =
        static_cast<long long>(std::floor(cx - r));
    const long long x1 =
        static_cast<long long>(std::ceil(cx + r));
    const long long y0 =
        static_cast<long long>(std::floor(cy - r));
    const long long y1 =
        static_cast<long long>(std::ceil(cy + r));
    // Smooth reads pre-stroke neighbours only.
    const std::vector<double> before_heights = heights_;
    StrokeRecord record;
    for (long long gy = y0; gy <= y1; ++gy) {
      for (long long gx = x0; gx <= x1; ++gx) {
        const double dx = static_cast<double>(gx) - cx;
        const double dy = static_cast<double>(gy) - cy;
        const double dist = std::sqrt(dx * dx + dy * dy);
        const double w = weight_at_t(dist / r);
        if (!(w > 0.0)) continue;
        if (gx < 0 || gy < 0 ||
            gx >= static_cast<long long>(width_) ||
            gy >= static_cast<long long>(height_)) {
          ++out.out_of_bounds_cells;
          continue;
        }
        const std::size_t x = static_cast<std::size_t>(gx);
        const std::size_t y = static_cast<std::size_t>(gy);
        const std::size_t idx = y * width_ + x;
        CellSnapshot snap;
        snap.index = idx;
        snap.height = heights_[idx];
        const std::size_t base = idx * layers_;
        snap.weights.assign(weights_.begin() + base,
                            weights_.begin() + base + layers_);
        const double amount = s.strength * w;
        bool clamped = false;
        switch (s.mode) {
          case BrushMode::Raise:
            heights_[idx] = clamp_height(heights_[idx] + amount,
                                         &clamped);
            break;
          case BrushMode::Lower:
            heights_[idx] = clamp_height(heights_[idx] - amount,
                                         &clamped);
            break;
          case BrushMode::Flatten: {
            const double blend = std::min(amount, 1.0);
            heights_[idx] = clamp_height(
                heights_[idx] +
                    (s.flatten_height - heights_[idx]) * blend,
                &clamped);
            break;
          }
          case BrushMode::Smooth: {
            double sum = 0.0;
            std::size_t n = 0;
            for (long long ny = gy - 1; ny <= gy + 1; ++ny) {
              for (long long nx = gx - 1; nx <= gx + 1; ++nx) {
                if (nx < 0 || ny < 0 ||
                    nx >= static_cast<long long>(width_) ||
                    ny >= static_cast<long long>(height_))
                  continue;
                sum += before_heights[static_cast<std::size_t>(ny) *
                                          width_ +
                                      static_cast<std::size_t>(nx)];
                ++n;
              }
            }
            const double avg = n ? sum / static_cast<double>(n)
                                 : heights_[idx];
            const double blend = std::min(amount, 1.0);
            heights_[idx] = clamp_height(
                heights_[idx] + (avg - heights_[idx]) * blend,
                &clamped);
            break;
          }
          case BrushMode::PaintWeight: {
            const double old_target =
                weights_[base + s.target_layer];
            const double new_target =
                std::min(old_target + std::min(amount, 1.0), 1.0);
            const double old_rest = 1.0 - old_target;
            const double new_rest = 1.0 - new_target;
            for (std::size_t l = 0; l < layers_; ++l) {
              if (l == s.target_layer) {
                weights_[base + l] = new_target;
              } else if (old_rest > 0.0) {
                weights_[base + l] *=
                    new_rest / old_rest;
              } else {
                weights_[base + l] = 0.0;
              }
            }
            break;
          }
        }
        if (clamped) ++out.height_clamped_cells;
        ++out.affected_cells;
        record.cells.push_back(std::move(snap));
      }
    }
    if (!record.cells.empty()) {
      undo_stack_.push_back(std::move(record));
      redo_stack_.clear();
      ++revision_;
    }
    return out;
  }

  // Exact restore: stored doubles are written back
  // verbatim, so heights/weights compare == afterwards.
  UndoResult undo() {
    UndoResult out;
    if (undo_stack_.empty()) {
      out.error = "TerrainBrushUndoStackEmpty";
      return out;
    }
    StrokeRecord record = std::move(undo_stack_.back());
    undo_stack_.pop_back();
    StrokeRecord redo;
    redo.cells.reserve(record.cells.size());
    for (const CellSnapshot& snap : record.cells) {
      CellSnapshot cur;
      cur.index = snap.index;
      cur.height = heights_[snap.index];
      const std::size_t base = snap.index * layers_;
      cur.weights.assign(weights_.begin() + base,
                         weights_.begin() + base + layers_);
      redo.cells.push_back(std::move(cur));
      heights_[snap.index] = snap.height;
      for (std::size_t l = 0; l < layers_; ++l)
        weights_[base + l] = snap.weights[l];
      ++out.restored_cells;
    }
    redo_stack_.push_back(std::move(redo));
    ++revision_;
    return out;
  }
  UndoResult redo() {
    UndoResult out;
    if (redo_stack_.empty()) {
      out.error = "TerrainBrushRedoStackEmpty";
      return out;
    }
    StrokeRecord record = std::move(redo_stack_.back());
    redo_stack_.pop_back();
    StrokeRecord undo_rec;
    undo_rec.cells.reserve(record.cells.size());
    for (const CellSnapshot& snap : record.cells) {
      CellSnapshot cur;
      cur.index = snap.index;
      cur.height = heights_[snap.index];
      const std::size_t base = snap.index * layers_;
      cur.weights.assign(weights_.begin() + base,
                         weights_.begin() + base + layers_);
      undo_rec.cells.push_back(std::move(cur));
      heights_[snap.index] = snap.height;
      for (std::size_t l = 0; l < layers_; ++l)
        weights_[base + l] = snap.weights[l];
      ++out.restored_cells;
    }
    undo_stack_.push_back(std::move(undo_rec));
    ++revision_;
    return out;
  }

 private:
  struct CellSnapshot {
    std::size_t index = 0;
    double height = 0.0;
    std::vector<double> weights;
  };
  struct StrokeRecord {
    std::vector<CellSnapshot> cells;
  };
  bool inside(std::size_t x, std::size_t y) const {
    return x < width_ && y < height_;
  }
  std::string cell_error(std::size_t x, std::size_t y) const {
    return "TerrainBrushCellOutOfRange:x=" + std::to_string(x) +
           ":y=" + std::to_string(y) +
           ":grid=" + std::to_string(width_) + "x" +
           std::to_string(height_);
  }
  std::string layer_error(std::size_t layer) const {
    return "TerrainBrushLayerOutOfRange:layer=" +
           std::to_string(layer) +
           ":layers=" + std::to_string(layers_);
  }
  double clamp_height(double v, bool* clamped) const {
    if (v < min_height_) {
      *clamped = true;
      return min_height_;
    }
    if (v > max_height_) {
      *clamped = true;
      return max_height_;
    }
    return v;
  }

  std::size_t width_ = 0;
  std::size_t height_ = 0;
  std::size_t layers_ = 0;
  double min_height_ = -1000.0;
  double max_height_ = 1000.0;
  std::vector<double> heights_;
  std::vector<double> weights_;
  std::vector<StrokeRecord> undo_stack_;
  std::vector<StrokeRecord> redo_stack_;
  std::uint64_t revision_ = 0;
};

inline std::string describe_doc(const TerrainBrushDoc& d) {
  return "TerrainBrushDoc grid=" + std::to_string(d.width()) +
         "x" + std::to_string(d.height()) +
         " layers=" + std::to_string(d.layers()) +
         " undo=" + std::to_string(d.undo_depth()) +
         " redo=" + std::to_string(d.redo_depth()) +
         " revision=" + std::to_string(d.revision()) +
         " real_window=NOT_VERIFIED real_mouse=NOT_VERIFIED "
         "real_gpu=NOT_VERIFIED";
}

}  // namespace wf::editor::terrain57
