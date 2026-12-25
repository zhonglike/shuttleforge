#include "weftforge/framework/tuning_ui.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <sstream>

namespace wf::framework {
namespace {

std::string fmt(double v) {
  char buf[64];
  std::snprintf(buf, sizeof(buf), "%.10g", v);
  return buf;
}

}  // namespace

TuningPanel::TuningPanel(Vehicle& vehicle)
    : vehicle_(vehicle), draft_(vehicle.tuning()) {
  fields_ = {
      {"mass_kg", "Mass", "kg", 600, 2500, 10},
      {"engine_force_n", "Engine force", "N", 2000, 30000, 250},
      {"brake_force_n", "Brake force", "N", 4000, 40000, 500},
      {"drag_coeff", "Drag coeff", "", 0.5, 6.0, 0.1},
      {"rolling_coeff", "Rolling coeff", "", 0.002, 0.05, 0.001},
      {"grip_mu", "Grip mu", "", 0.3, 2.0, 0.05},
      {"wheelbase_m", "Wheelbase", "m", 1.8, 4.0, 0.05},
      {"max_steer_rad", "Max steer", "rad", 0.1, 1.0, 0.01},
  };
  float y = 0.0f;
  for (const auto& f : fields_) {
    (void)navigator_.add_item({f.id, UiRect{0, y, 320, 28}, true});
    y += 32.0f;
  }
  (void)navigator_.set_focus(fields_.front().id);
}

const TuningFieldDesc* TuningPanel::find_field(const std::string& id) const {
  for (const auto& f : fields_)
    if (f.id == id) return &f;
  return nullptr;
}

double* TuningPanel::draft_slot(const std::string& id) {
  if (id == "mass_kg") return &draft_.mass_kg;
  if (id == "engine_force_n") return &draft_.engine_force_n;
  if (id == "brake_force_n") return &draft_.brake_force_n;
  if (id == "drag_coeff") return &draft_.drag_coeff;
  if (id == "rolling_coeff") return &draft_.rolling_coeff;
  if (id == "grip_mu") return &draft_.grip_mu;
  if (id == "wheelbase_m") return &draft_.wheelbase_m;
  if (id == "max_steer_rad") return &draft_.max_steer_rad;
  return nullptr;
}
const double* TuningPanel::draft_slot(const std::string& id) const {
  return const_cast<TuningPanel*>(this)->draft_slot(id);
}

std::string TuningPanel::focused_id() const { return navigator_.focused_id(); }

bool TuningPanel::dirty() const {
  const VehicleTuning& a = vehicle_.tuning();
  return draft_.mass_kg != a.mass_kg ||
         draft_.engine_force_n != a.engine_force_n ||
         draft_.brake_force_n != a.brake_force_n ||
         draft_.drag_coeff != a.drag_coeff ||
         draft_.rolling_coeff != a.rolling_coeff ||
         draft_.grip_mu != a.grip_mu ||
         draft_.wheelbase_m != a.wheelbase_m ||
         draft_.max_steer_rad != a.max_steer_rad;
}

Status TuningPanel::move_focus(UiNavDirection direction) {
  navigator_.move(direction);
  return ok_status();
}
Status TuningPanel::focus_field(const std::string& id) {
  if (!find_field(id))
    return make_error(ErrorCode::NotFound, "tuning field unknown: " + id);
  return navigator_.set_focus(id);
}

Result<double> TuningPanel::adjust_focused(int steps) {
  const std::string id = focused_id();
  const TuningFieldDesc* f = find_field(id);
  double* slot = draft_slot(id);
  if (!f || !slot)
    return make_error(ErrorCode::NotInitialized, "tuning panel has no focus");
  *slot = std::clamp(*slot + steps * f->step, f->min_value, f->max_value);
  return *slot;
}

Status TuningPanel::set_field_text(const std::string& id,
                                   const std::string& text) {
  const TuningFieldDesc* f = find_field(id);
  if (!f)
    return make_error(ErrorCode::NotFound, "tuning field unknown: " + id);
  double value = 0.0;
  const char* begin = text.data();
  const char* end = text.data() + text.size();
  auto [ptr, ec] = std::from_chars(begin, end, value);
  if (ec != std::errc() || ptr != end || !std::isfinite(value))
    return make_error(ErrorCode::ParseError,
                      "tuning value not a number for " + id + ": " + text);
  if (value < f->min_value || value > f->max_value)
    return make_error(ErrorCode::OutOfRange,
                      "tuning value out of range for " + id + ": " + text);
  *draft_slot(id) = value;
  return ok_status();
}

Result<double> TuningPanel::draft_value(const std::string& id) const {
  const double* slot = draft_slot(id);
  if (!slot)
    return make_error(ErrorCode::NotFound, "tuning field unknown: " + id);
  return *slot;
}

Result<double> TuningPanel::applied_value(const std::string& id) const {
  const VehicleTuning& a = vehicle_.tuning();
  if (id == "mass_kg") return a.mass_kg;
  if (id == "engine_force_n") return a.engine_force_n;
  if (id == "brake_force_n") return a.brake_force_n;
  if (id == "drag_coeff") return a.drag_coeff;
  if (id == "rolling_coeff") return a.rolling_coeff;
  if (id == "grip_mu") return a.grip_mu;
  if (id == "wheelbase_m") return a.wheelbase_m;
  if (id == "max_steer_rad") return a.max_steer_rad;
  return make_error(ErrorCode::NotFound, "tuning field unknown: " + id);
}

Status TuningPanel::apply() { return vehicle_.apply_tuning(draft_); }
void TuningPanel::revert() { draft_ = vehicle_.tuning(); }
void TuningPanel::reset_draft_to_defaults() { draft_ = VehicleTuning{}; }

std::vector<TuningDisplayRow> TuningPanel::display_rows() const {
  std::vector<TuningDisplayRow> rows;
  for (const auto& f : fields_) {
    TuningDisplayRow row;
    row.id = f.id;
    row.focused = (f.id == focused_id());
    row.dirty = (*draft_slot(f.id) != applied_value(f.id).value());
    row.text = f.label + ": " + fmt(*draft_slot(f.id)) +
               (f.unit.empty() ? "" : " " + f.unit) + " [" +
               fmt(f.min_value) + ".." + fmt(f.max_value) + "]";
    rows.push_back(std::move(row));
  }
  return rows;
}

std::string TuningPanel::serialize_setup() const {
  std::ostringstream out;
  out << "wf-tuning-setup v" << kTuningSaveVersion << "\n";
  for (const auto& f : fields_)
    out << f.id << " " << fmt(*draft_slot(f.id)) << "\n";
  return out.str();
}

Status TuningPanel::deserialize_setup(const std::string& text) {
  std::istringstream in(text);
  std::string line;
  if (!std::getline(in, line) ||
      line != "wf-tuning-setup v" + std::to_string(kTuningSaveVersion))
    return make_error(ErrorCode::ParseError,
                      "tuning setup header/version mismatch");
  VehicleTuning candidate = draft_;
  TuningPanel probe(vehicle_);
  probe.draft_ = candidate;
  std::size_t seen = 0;
  while (std::getline(in, line)) {
    if (line.empty()) continue;
    std::istringstream ls(line);
    std::string id, value_text, extra;
    if (!(ls >> id >> value_text) || (ls >> extra))
      return make_error(ErrorCode::ParseError,
                        "tuning setup malformed line: " + line);
    Status s = probe.set_field_text(id, value_text);
    if (!s.ok()) return s;
    ++seen;
  }
  if (seen != fields_.size())
    return make_error(ErrorCode::ParseError,
                      "tuning setup field count mismatch");
  draft_ = probe.draft_;
  return ok_status();
}

}  // namespace wf::framework
