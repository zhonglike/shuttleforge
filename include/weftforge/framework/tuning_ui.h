#pragma once

// WEFTFORGE framework: M7 Racing tuning UI (Q6;
// WF-M7-BATCH5-REVIEW-001: tuning model accepted, tuning
// UI actual-interaction evidence owed for Q6 VERIFIED).
//
// Renderer-agnostic panel model the UI runtime binds to:
// field descriptors with display label/unit/range/step,
// focus navigation through UiFocusNavigator (keyboard /
// gamepad Next/Previous/Up/Down), step adjustment and
// text entry on a draft copy, Apply through the validated
// Vehicle::apply_tuning path (named rejection leaves both
// vehicle and draft untouched), Revert to applied values,
// and versioned text save/restore of a setup. Display rows
// are produced for the renderer; no pixels are claimed
// here (Win32 visible window stays NOT VERIFIED, stage 6).

#include <cstddef>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/framework/racing.h"
#include "weftforge/framework/ui_foundation.h"

namespace wf::framework {

struct TuningFieldDesc {
  std::string id;     // stable, e.g. "engine_force_n"
  std::string label;  // display label
  std::string unit;   // display unit, may be empty
  double min_value = 0.0;
  double max_value = 0.0;
  double step = 0.0;  // one adjust increment, > 0
};

struct TuningDisplayRow {
  std::string id;
  std::string text;  // "Label: value unit [min..max]"
  bool focused = false;
  bool dirty = false;  // draft differs from applied vehicle value
};

class TuningPanel {
 public:
  // Binds to a vehicle (not owned). Draft starts as the
  // vehicle's applied tuning; first field focused.
  explicit TuningPanel(Vehicle& vehicle);

  const std::vector<TuningFieldDesc>& fields() const { return fields_; }
  const VehicleTuning& draft() const { return draft_; }
  std::string focused_id() const;
  bool dirty() const;  // any draft field != applied

  // Focus movement (wraps; disabled never happens here).
  Status move_focus(UiNavDirection direction);
  Status focus_field(const std::string& id);

  // Adjust focused field by +/- steps (clamped to range;
  // returns the new draft value). steps may be any int.
  Result<double> adjust_focused(int steps);
  // Text entry for a field: strict parse, range-checked;
  // rejection is named and leaves the draft unchanged.
  Status set_field_text(const std::string& id, const std::string& text);
  Result<double> draft_value(const std::string& id) const;
  Result<double> applied_value(const std::string& id) const;

  // Apply draft to the vehicle through validated path.
  // On rejection the vehicle keeps its previous setup.
  Status apply();
  // Discard draft edits back to applied values.
  void revert();
  // Reset draft to factory defaults (not applied until
  // apply()).
  void reset_draft_to_defaults();

  std::vector<TuningDisplayRow> display_rows() const;

  // Versioned setup persistence (save loop). Restore is
  // all-or-nothing: any malformed/unknown/out-of-range
  // entry rejects named and leaves draft+vehicle intact.
  // Restore loads into the draft only; apply() commits.
  static constexpr std::uint32_t kTuningSaveVersion = 1;
  std::string serialize_setup() const;
  Status deserialize_setup(const std::string& text);

 private:
  double* draft_slot(const std::string& id);
  const double* draft_slot(const std::string& id) const;
  const TuningFieldDesc* find_field(const std::string& id) const;

  Vehicle& vehicle_;
  VehicleTuning draft_;
  std::vector<TuningFieldDesc> fields_;
  UiFocusNavigator navigator_;
};

}  // namespace wf::framework
