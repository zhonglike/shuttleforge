#pragma once

// Shuttleforge editor step 7 (fifty-seventh cut,
// 2026-12-26): animation blueprint state machine, data
// layer. States carry blend clips whose weights are
// normalised on read; transitions carry a parameter
// comparison condition, a priority and a blend duration.
// Advance is caller-driven with an explicit dt (no wall
// clock): outgoing transitions are tried in (priority,
// id) order so the same parameter values always pick the
// same transition, blend weights between the outgoing
// and incoming state always sum to 1, unreachable states
// are reported by name from the entry state, and illegal
// transitions (missing states, self loops, undeclared
// parameters, forced moves with no edge or an unmet
// condition) are refused by name. Header-only;
// real-window graph editing and real skeletal playback
// NOT_VERIFIED.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace wf::editor::anim57 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealPlaybackVerified = false;
inline constexpr double kMaxBlendDurationS = 10.0;
inline constexpr double kMaxAdvanceDtS = 10.0;

enum class CompareOp {
  Greater,
  Less,
  GreaterEqual,
  LessEqual,
  Equal,
  NotEqual
};

inline const char* compare_op_name(CompareOp op) {
  switch (op) {
    case CompareOp::Greater: return ">";
    case CompareOp::Less: return "<";
    case CompareOp::GreaterEqual: return ">=";
    case CompareOp::LessEqual: return "<=";
    case CompareOp::Equal: return "==";
    case CompareOp::NotEqual: return "!=";
  }
  return "?";
}

struct TransitionCondition {
  std::string parameter;
  CompareOp op = CompareOp::Greater;
  double threshold = 0.0;
  double epsilon = 1e-6;  // Equal / NotEqual tolerance
};

inline bool condition_holds(const TransitionCondition& c,
                            double value) {
  if (!std::isfinite(value) || !std::isfinite(c.threshold))
    return false;
  switch (c.op) {
    case CompareOp::Greater: return value > c.threshold;
    case CompareOp::Less: return value < c.threshold;
    case CompareOp::GreaterEqual: return value >= c.threshold;
    case CompareOp::LessEqual: return value <= c.threshold;
    case CompareOp::Equal:
      return std::fabs(value - c.threshold) <= c.epsilon;
    case CompareOp::NotEqual:
      return std::fabs(value - c.threshold) > c.epsilon;
  }
  return false;
}

struct BlendClip {
  std::string clip;
  double weight = 1.0;  // >= 0; normalised on read
};

struct AnimState {
  std::uint32_t id = 0;
  std::string name;
  std::vector<BlendClip> clips;
};

struct AnimTransition {
  std::uint32_t id = 0;
  std::uint32_t from = 0;
  std::uint32_t to = 0;
  TransitionCondition condition;
  int priority = 0;  // lower tries first
  double blend_duration_s = 0.25;  // [0, kMaxBlendDurationS]
};

struct AdvanceResult {
  std::string error;
  bool transitioned = false;   // a transition started/finished
  bool blending = false;       // still cross-fading after dt
  std::uint32_t from = 0;
  std::uint32_t to = 0;
  double blend_progress = 1.0;  // 1 = fully in `to`
  bool ok() const { return error.empty(); }
};

struct UnreachableReport {
  std::string error;
  std::vector<std::uint32_t> state_ids;  // sorted ascending
  std::vector<std::string> state_names;  // aligned with ids
  bool ok() const { return error.empty(); }
};

class AnimBlueprint {
 public:
  const std::vector<AnimState>& states() const { return states_; }
  const std::vector<AnimTransition>& transitions() const {
    return transitions_;
  }
  const std::map<std::string, double>& parameters() const {
    return parameters_;
  }
  std::uint64_t revision() const { return revision_; }
  std::uint32_t entry_state() const { return entry_; }
  std::uint32_t current_state() const { return current_; }
  bool blending() const { return blend_to_ != 0; }
  double blend_progress() const {
    return blend_to_ == 0 ? 1.0 : blend_progress_;
  }
  const AnimState* find_state(std::uint32_t id) const {
    for (const AnimState& s : states_)
      if (s.id == id) return &s;
    return nullptr;
  }
  const AnimTransition* find_transition(std::uint32_t id) const {
    for (const AnimTransition& t : transitions_)
      if (t.id == id) return &t;
    return nullptr;
  }

  std::string declare_parameter(const std::string& name,
                                double default_value) {
    if (name.empty()) return "AnimBlueprintParameterNameEmpty";
    if (!std::isfinite(default_value))
      return "AnimBlueprintParameterDefaultNotFinite:name=" + name;
    if (parameters_.count(name))
      return "AnimBlueprintDuplicateParameter:name=" + name;
    parameters_[name] = default_value;
    ++revision_;
    return "";
  }
  std::string set_parameter(const std::string& name, double value) {
    auto it = parameters_.find(name);
    if (it == parameters_.end())
      return "AnimBlueprintParameterUndeclared:name=" + name;
    if (!std::isfinite(value))
      return "AnimBlueprintParameterValueNotFinite:name=" + name;
    it->second = value;
    ++revision_;
    return "";
  }

  std::string add_state(AnimState state) {
    if (state.id == 0) return "AnimBlueprintStateIdZero";
    if (find_state(state.id))
      return "AnimBlueprintDuplicateStateId:id=" +
             std::to_string(state.id);
    if (state.name.empty())
      return "AnimBlueprintStateNameEmpty:id=" +
             std::to_string(state.id);
    for (const AnimState& s : states_)
      if (s.name == state.name)
        return "AnimBlueprintDuplicateStateName:name=" +
               state.name;
    if (state.clips.empty())
      return "AnimBlueprintStateClipsEmpty:name=" + state.name;
    double sum = 0.0;
    std::set<std::string> seen;
    for (const BlendClip& c : state.clips) {
      if (c.clip.empty())
        return "AnimBlueprintClipNameEmpty:state=" + state.name;
      if (!seen.insert(c.clip).second)
        return "AnimBlueprintDuplicateClip:state=" + state.name +
               ":clip=" + c.clip;
      if (!std::isfinite(c.weight) || c.weight < 0.0)
        return "AnimBlueprintClipWeightInvalid:state=" +
               state.name + ":clip=" + c.clip;
      sum += c.weight;
    }
    if (!(sum > 0.0))
      return "AnimBlueprintClipWeightSumZero:state=" + state.name;
    states_.push_back(std::move(state));
    ++revision_;
    return "";
  }

  std::string add_transition(AnimTransition t) {
    if (t.id == 0) return "AnimBlueprintTransitionIdZero";
    if (find_transition(t.id))
      return "AnimBlueprintDuplicateTransitionId:id=" +
             std::to_string(t.id);
    if (!find_state(t.from))
      return "AnimBlueprintTransitionFromStateMissing:id=" +
             std::to_string(t.from);
    if (!find_state(t.to))
      return "AnimBlueprintTransitionToStateMissing:id=" +
             std::to_string(t.to);
    if (t.from == t.to)
      return "AnimBlueprintSelfTransition:state=" +
             std::to_string(t.from);
    if (!parameters_.count(t.condition.parameter))
      return "AnimBlueprintConditionParameterUndeclared:name=" +
             t.condition.parameter;
    if (!std::isfinite(t.condition.threshold))
      return "AnimBlueprintConditionThresholdNotFinite:parameter=" +
             t.condition.parameter;
    if (!std::isfinite(t.condition.epsilon) ||
        t.condition.epsilon < 0.0)
      return "AnimBlueprintConditionEpsilonInvalid:parameter=" +
             t.condition.parameter;
    if (!std::isfinite(t.blend_duration_s) ||
        t.blend_duration_s < 0.0 ||
        t.blend_duration_s > kMaxBlendDurationS)
      return "AnimBlueprintBlendDurationInvalid:duration_s=" +
             std::to_string(t.blend_duration_s);
    for (const AnimTransition& e : transitions_) {
      if (e.from == t.from && e.to == t.to &&
          e.condition.parameter == t.condition.parameter &&
          e.condition.op == t.condition.op &&
          e.condition.threshold == t.condition.threshold)
        return "AnimBlueprintDuplicateTransition:from=" +
               std::to_string(t.from) +
               ":to=" + std::to_string(t.to) +
               ":parameter=" + t.condition.parameter;
    }
    transitions_.push_back(std::move(t));
    ++revision_;
    return "";
  }

  std::string set_entry_state(std::uint32_t id) {
    if (!find_state(id))
      return "AnimBlueprintEntryStateMissing:id=" +
             std::to_string(id);
    entry_ = id;
    if (current_ == 0) current_ = id;
    ++revision_;
    return "";
  }

  // Back to the entry state, blend cleared. Parameters
  // keep their values (caller resets them if wanted).
  std::string reset() {
    if (entry_ == 0) return "AnimBlueprintEntryStateNotSet";
    current_ = entry_;
    blend_to_ = 0;
    blend_progress_ = 1.0;
    blend_duration_s_ = 0.0;
    ++revision_;
    return "";
  }

  // States not reachable from the entry state following
  // transition edges (conditions ignored: a state behind
  // an unsatisfiable condition is still structurally
  // reachable, and that distinction is the caller's).
  UnreachableReport unreachable_states() const {
    UnreachableReport out;
    if (entry_ == 0) {
      out.error = "AnimBlueprintEntryStateNotSet";
      return out;
    }
    std::set<std::uint32_t> seen{entry_};
    std::vector<std::uint32_t> stack{entry_};
    while (!stack.empty()) {
      const std::uint32_t id = stack.back();
      stack.pop_back();
      for (const AnimTransition& t : transitions_) {
        if (t.from == id && seen.insert(t.to).second)
          stack.push_back(t.to);
      }
    }
    std::vector<const AnimState*> missing;
    for (const AnimState& s : states_)
      if (!seen.count(s.id)) missing.push_back(&s);
    std::sort(missing.begin(), missing.end(),
              [](const AnimState* a, const AnimState* b) {
                return a->id < b->id;
              });
    for (const AnimState* s : missing) {
      out.state_ids.push_back(s->id);
      out.state_names.push_back(s->name);
    }
    return out;
  }

  // Normalised clip weights inside one state (sum 1).
  // Empty map when the state is missing.
  std::map<std::string, double> state_clip_weights(
      std::uint32_t id) const {
    std::map<std::string, double> out;
    const AnimState* s = find_state(id);
    if (!s) return out;
    double sum = 0.0;
    for (const BlendClip& c : s->clips) sum += c.weight;
    if (!(sum > 0.0)) return out;
    for (const BlendClip& c : s->clips)
      out[c.clip] = c.weight / sum;
    return out;
  }

  // State weights right now: {current: 1} when settled,
  // {from: 1-p, to: p} mid-blend. Always sums to 1 when
  // a current state exists; empty before entry is set.
  std::map<std::uint32_t, double> current_state_weights() const {
    std::map<std::uint32_t, double> out;
    if (current_ == 0) return out;
    if (blend_to_ == 0) {
      out[current_] = 1.0;
      return out;
    }
    out[current_] = 1.0 - blend_progress_;
    out[blend_to_] = blend_progress_;
    return out;
  }

  // Combined clip weights across the active state(s),
  // normalised to sum 1.
  std::map<std::string, double> current_clip_weights() const {
    std::map<std::string, double> out;
    double sum = 0.0;
    for (const auto& [state_id, state_w] :
         current_state_weights()) {
      for (const auto& [clip, clip_w] :
           state_clip_weights(state_id)) {
        out[clip] += state_w * clip_w;
        sum += state_w * clip_w;
      }
    }
    if (sum > 0.0)
      for (auto& [clip, w] : out) w /= sum;
    return out;
  }

  // Advance by dt. Mid-blend, dt only progresses the
  // blend; once settled, outgoing transitions are tried
  // in (priority, id) order and the first whose condition
  // holds starts (leftover dt beyond a finished blend is
  // not carried into transition evaluation, keeping the
  // step deterministic and easy to reason about).
  AdvanceResult advance(double dt_s) {
    AdvanceResult out;
    out.from = current_;
    out.to = blend_to_ != 0 ? blend_to_ : current_;
    if (entry_ == 0 || current_ == 0) {
      out.error = "AnimBlueprintEntryStateNotSet";
      return out;
    }
    if (!std::isfinite(dt_s) || dt_s < 0.0 ||
        dt_s > kMaxAdvanceDtS) {
      out.error = "AnimBlueprintAdvanceDtInvalid:dt_s=" +
                  std::to_string(dt_s);
      return out;
    }
    if (blend_to_ != 0) {
      blend_progress_ += dt_s / blend_duration_s_;
      if (blend_progress_ >= 1.0) {
        current_ = blend_to_;
        blend_to_ = 0;
        blend_progress_ = 1.0;
        blend_duration_s_ = 0.0;
        out.transitioned = true;
        out.blending = false;
        out.from = out.to;
        out.to = current_;
        out.blend_progress = 1.0;
      } else {
        out.blending = true;
        out.blend_progress = blend_progress_;
      }
      ++revision_;
      return out;
    }
    std::vector<const AnimTransition*> outgoing;
    for (const AnimTransition& t : transitions_)
      if (t.from == current_) outgoing.push_back(&t);
    std::sort(outgoing.begin(), outgoing.end(),
              [](const AnimTransition* a, const AnimTransition* b) {
                if (a->priority != b->priority)
                  return a->priority < b->priority;
                return a->id < b->id;
              });
    for (const AnimTransition* t : outgoing) {
      const auto it = parameters_.find(t->condition.parameter);
      if (it == parameters_.end() ||
          !condition_holds(t->condition, it->second))
        continue;
      out.transitioned = true;
      out.from = current_;
      out.to = t->to;
      if (t->blend_duration_s <= 0.0) {
        current_ = t->to;
        out.blending = false;
        out.blend_progress = 1.0;
      } else {
        blend_to_ = t->to;
        blend_duration_s_ = t->blend_duration_s;
        blend_progress_ =
            std::min(dt_s / blend_duration_s_, 1.0);
        if (blend_progress_ >= 1.0) {
          current_ = blend_to_;
          blend_to_ = 0;
          blend_progress_ = 1.0;
          blend_duration_s_ = 0.0;
          out.blending = false;
        } else {
          out.blending = true;
        }
        out.blend_progress = blend_progress_;
      }
      ++revision_;
      return out;
    }
    out.from = current_;
    out.to = current_;
    out.blend_progress = 1.0;
    return out;
  }

  // Forced move (editor preview / debug): legal only
  // along an existing edge whose condition currently
  // holds; anything else is refused by name and the
  // machine does not move.
  AdvanceResult force_transition(std::uint32_t to) {
    AdvanceResult out;
    out.from = current_;
    out.to = to;
    if (entry_ == 0 || current_ == 0) {
      out.error = "AnimBlueprintEntryStateNotSet";
      return out;
    }
    if (!find_state(to)) {
      out.error = "AnimBlueprintTransitionToStateMissing:id=" +
                  std::to_string(to);
      return out;
    }
    if (blend_to_ != 0) {
      out.error = "AnimBlueprintTransitionWhileBlending:from=" +
                  std::to_string(current_) +
                  ":to=" + std::to_string(blend_to_);
      return out;
    }
    const AnimTransition* edge = nullptr;
    for (const AnimTransition& t : transitions_) {
      if (t.from != current_ || t.to != to) continue;
      if (!edge || t.priority < edge->priority ||
          (t.priority == edge->priority && t.id < edge->id))
        edge = &t;
    }
    if (!edge) {
      out.error = "AnimBlueprintIllegalTransition:from=" +
                  std::to_string(current_) +
                  ":to=" + std::to_string(to);
      return out;
    }
    const auto it = parameters_.find(edge->condition.parameter);
    if (it == parameters_.end() ||
        !condition_holds(edge->condition, it->second)) {
      out.error =
          "AnimBlueprintTransitionConditionNotMet:from=" +
          std::to_string(current_) + ":to=" + std::to_string(to) +
          ":parameter=" + edge->condition.parameter +
          ":condition=" + edge->condition.parameter +
          compare_op_name(edge->condition.op) +
          std::to_string(edge->condition.threshold);
      return out;
    }
    current_ = to;
    out.transitioned = true;
    out.blending = false;
    out.blend_progress = 1.0;
    ++revision_;
    return out;
  }

 private:
  std::vector<AnimState> states_;
  std::vector<AnimTransition> transitions_;
  std::map<std::string, double> parameters_;
  std::uint32_t entry_ = 0;
  std::uint32_t current_ = 0;
  std::uint32_t blend_to_ = 0;
  double blend_progress_ = 1.0;
  double blend_duration_s_ = 0.0;
  std::uint64_t revision_ = 0;
};

inline std::string describe_blueprint(const AnimBlueprint& b) {
  return "AnimBlueprint states=" +
         std::to_string(b.states().size()) +
         " transitions=" + std::to_string(b.transitions().size()) +
         " parameters=" + std::to_string(b.parameters().size()) +
         " entry=" + std::to_string(b.entry_state()) +
         " current=" + std::to_string(b.current_state()) +
         " blending=" + (b.blending() ? "1" : "0") +
         " revision=" + std::to_string(b.revision()) +
         " real_window=NOT_VERIFIED "
         "real_playback=NOT_VERIFIED";
}

}  // namespace wf::editor::anim57
