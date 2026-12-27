#pragma once

// Shuttleforge editor step: curve141 bound to a
// sequencer clip channel (one-hundred-forty-second
// cut B group, 2026-12-27). The 141st cut shipped
// the keyframe tangent / easing curve editor as a
// section of the Sequencer panel (panels76
// draw_sequencer, over sequencer56) with the named
// gap "not bound to a sequencer clip channel".
// This cut closes that gap: a clip channel may
// reference a named curve from a curve library,
// and playhead evaluation of a bound channel runs
// the curve141 piecewise evaluation (stepped hold /
// linear lerp / auto Catmull-Rom Hermite /
// weighted bezier solve) instead of the legacy
// SeqKey channel evaluation. It is a section of
// the same Sequencer panel, not a new panel: it
// is not registered, the panel registry stays 68
// and the i18n table stays 114; the section copy
// is English matching the Sequencer panel, so the
// CJK atlas merge (359) ripple is zero.
// editor_app.cpp is unchanged (reached through
// the existing sequencer dispatch).
//
// Model: the library holds named curve141 curves.
// A binding is one (clip_id, channel) pair naming
// one library curve. Curve key times are
// clip-local seconds, the same domain as
// SeqKey.t: at global time t the bound channel
// evaluates its curve at local time
// t - clip.start_s, with curve141 end values
// holding outside the key range. Binding does not
// rescale curve time to the clip length; a clip
// trimmed shorter than the curve simply never
// reaches the curve tail while active. A bound
// channel's legacy SeqKeys stay authored in the
// clip and take over again on unbind; while bound
// they are reported beside the curve value, never
// blended into it. Blended playhead evaluation
// (evaluate_blended142) mirrors the M10
// Sequencer::blended weighting (clip fade weight,
// muted tracks excluded) with bound channels
// reading their curve and unbound channels their
// legacy keys.
//
// Every edit is transactional: bind / unbind /
// rebind (change curve) and library add / replace
// / remove validate a candidate state whole and
// commit only on success; a named refusal leaves
// the state byte-identical (serialize_bind142).
// Removing a library curve that bindings still
// reference is allowed and does not cascade: the
// binding row stays, reported by name as dangling
// (CurveBind142DanglingCurve:...), its value is
// withheld rather than silently falling back to
// the legacy keys, and re-adding a curve of that
// name heals the row. Bindings whose clip or
// channel was removed from the panel likewise
// stay as named dangling rows and can still be
// unbound or rebound; no binding row is ever
// dropped silently.
//
// Honest gaps: curve / binding persistence to disk
// or project files is NOT_DONE (serialize_bind142
// is a canonical in-memory form for identity
// checks, not a saved format); real window, real
// click/drag and GPU rendering NOT_VERIFIED
// (headless injected ImGui IO + CPU rasterisation
// only). A3 is not authorized and no AiPolicy is
// widened here. Header-only; needs the vendored
// ImGui include path for the section render.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_curve141.h"
#include "weftforge/editor/editor_sequencer_panel56.h"

namespace wf::editor::curvebind142 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInSequencer = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kBoundToClipChannel = true;
inline constexpr std::size_t kAppPanelCount142 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxCurves142 = 64;
inline constexpr std::size_t kMaxBindings142 = 256;
inline constexpr std::size_t kMaxChannelLen142 = 64;

namespace detail {
inline std::string err142(const char* name,
                          const std::string& detail) {
  std::string out = "CurveBind142";
  out += name;
  if (!detail.empty()) out += ":" + detail;
  return out;
}
inline std::string num142(double value) {
  char buffer[64];
  std::snprintf(buffer, sizeof(buffer), "%.17g", value);
  return buffer;
}
inline std::string binding_tag142(
    std::uint64_t clip_id, const std::string& channel,
    const std::string& curve_name) {
  return "clip=" + std::to_string(clip_id) +
         " channel=" + channel + " curve=" + curve_name;
}
inline bool channel_name_ok142(const std::string& name) {
  if (name.empty() || name.size() > kMaxChannelLen142)
    return false;
  for (char c : name) {
    const unsigned char u = static_cast<unsigned char>(c);
    if (u < 0x20 || u == 0x7f) return false;
  }
  return true;
}
}  // namespace detail

// ---- State -----------------------------------------
// One binding: clip channel -> named library curve.
struct ChannelBinding142 {
  std::uint64_t clip_id = 0;
  std::string channel;
  std::string curve_name;
};

struct BindState142 {
  // Named curves, insertion order; names unique.
  std::vector<curve141::Curve141> library;
  // Bindings, insertion order; (clip_id, channel)
  // unique. A binding may dangle (its curve, clip
  // or channel gone) and still belongs here.
  std::vector<ChannelBinding142> bindings;
  // Section UI selection (not part of the binding
  // identity; serialize_bind142 excludes it).
  std::uint64_t ui_clip_id = 0;  // 0 = first clip
  std::string ui_channel;        // "" = first channel
  std::string ui_curve;          // "" = first curve
  std::string last_error;
  std::string last_status;
};

inline const curve141::Curve141* find_curve142(
    const BindState142& state, const std::string& name) {
  for (const curve141::Curve141& curve : state.library)
    if (curve.name == name) return &curve;
  return nullptr;
}

inline const ChannelBinding142* find_binding142(
    const BindState142& state, std::uint64_t clip_id,
    const std::string& channel) {
  for (const ChannelBinding142& binding : state.bindings)
    if (binding.clip_id == clip_id &&
        binding.channel == channel)
      return &binding;
  return nullptr;
}

// Structural validation of the whole state. A
// dangling reference is a legal state (reported
// per row), so existence of the named curve /
// clip / channel is deliberately not required
// here; uniqueness and name shape are.
inline std::string validate_bind_state142(
    const BindState142& state) {
  if (state.library.size() > kMaxCurves142)
    return detail::err142(
        "TooManyCurves",
        "curves=" + std::to_string(state.library.size()));
  for (std::size_t i = 0; i < state.library.size(); ++i) {
    const std::string valid =
        curve141::validate_curve141(state.library[i]);
    if (!valid.empty()) return valid;
    for (std::size_t j = i + 1; j < state.library.size();
         ++j)
      if (state.library[j].name == state.library[i].name)
        return detail::err142("DuplicateCurveName",
                              "curve=" +
                                  state.library[i].name);
  }
  if (state.bindings.size() > kMaxBindings142)
    return detail::err142(
        "TooManyBindings",
        "bindings=" + std::to_string(state.bindings.size()));
  for (std::size_t i = 0; i < state.bindings.size(); ++i) {
    const ChannelBinding142& binding = state.bindings[i];
    if (binding.clip_id == 0)
      return detail::err142("BindingClipIdZero",
                            "channel=" + binding.channel);
    if (!detail::channel_name_ok142(binding.channel))
      return detail::err142("ChannelNameInvalid",
                            "channel=" + binding.channel);
    if (binding.curve_name.empty() ||
        binding.curve_name.size() >
            curve141::kMaxNameLen141)
      return detail::err142("CurveNameInvalid",
                            "curve=" + binding.curve_name);
    for (std::size_t j = i + 1; j < state.bindings.size();
         ++j) {
      const ChannelBinding142& other = state.bindings[j];
      if (other.clip_id == binding.clip_id &&
          other.channel == binding.channel)
        return detail::err142(
            "DuplicateBinding",
            detail::binding_tag142(binding.clip_id,
                                   binding.channel,
                                   binding.curve_name));
    }
  }
  return "";
}

// Canonical in-memory form (library curves in
// curve141 text form, then binding lines), for
// byte-identical refusal checks. Not a saved
// format: persistence is NOT_DONE.
inline std::string serialize_bind142(
    const BindState142& state) {
  std::string out = "weftforge-curvebind142 1\n";
  out += "curves " + std::to_string(state.library.size()) +
         "\n";
  for (const curve141::Curve141& curve : state.library)
    out += curve141::serialize141(curve);
  out +=
      "bindings " + std::to_string(state.bindings.size()) +
      "\n";
  for (const ChannelBinding142& binding : state.bindings)
    out += "bind " + std::to_string(binding.clip_id) + " " +
           binding.channel + " " + binding.curve_name +
           "\n";
  out += "end\n";
  return out;
}

// Seeded state for the panel: the 141 default
// curve stored under its own name, no bindings,
// so the section is usable before any store.
inline BindState142 make_default_bind_state142() {
  BindState142 state;
  state.library.push_back(curve141::make_default_curve141());
  return state;
}

namespace detail {
// Commit a candidate only when it validates
// whole; on refusal the state is untouched.
inline std::string commit142(BindState142* state,
                             BindState142 candidate) {
  const std::string valid = validate_bind_state142(candidate);
  if (!valid.empty()) return valid;
  candidate.ui_clip_id = state->ui_clip_id;
  candidate.ui_channel = state->ui_channel;
  candidate.ui_curve = state->ui_curve;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
// Locked-track refusal when the clip still exists
// on a locked track; a missing clip (dangling
// binding) is not locked, so cleanup edits on it
// stay possible.
inline std::string check_not_locked142(
    const sequencer56::SequencerPanel& panel,
    std::uint64_t clip_id) {
  const sequencer56::PanelClip* clip =
      panel.find_clip(clip_id);
  if (clip == nullptr) return "";
  const sequencer56::PanelTrack* track =
      panel.find_track(clip->track_id);
  if (track != nullptr && track->locked)
    return err142("TrackLocked",
                  "track=" + std::to_string(track->id) +
                      " clip=" + std::to_string(clip_id));
  return "";
}
}  // namespace detail

// ---- Library edits (transactional) -----------------
inline std::string add_curve142(
    BindState142* state, const curve141::Curve141& curve) {
  if (state == nullptr)
    return detail::err142("NullTarget", "add_curve");
  const std::string valid =
      curve141::validate_curve141(curve);
  if (!valid.empty()) return valid;
  if (find_curve142(*state, curve.name) != nullptr)
    return detail::err142("DuplicateCurveName",
                          "curve=" + curve.name);
  if (state->library.size() >= kMaxCurves142)
    return detail::err142(
        "TooManyCurves",
        "curves=" + std::to_string(state->library.size()));
  BindState142 candidate = *state;
  candidate.library.push_back(curve);
  return detail::commit142(state, std::move(candidate));
}

// Replace the stored curve of the same name (the
// editor curve written back over its library
// entry). Bindings referencing the name follow
// the new shape; that is the point of a named
// reference.
inline std::string replace_curve142(
    BindState142* state, const curve141::Curve141& curve) {
  if (state == nullptr)
    return detail::err142("NullTarget", "replace_curve");
  const std::string valid =
      curve141::validate_curve141(curve);
  if (!valid.empty()) return valid;
  if (find_curve142(*state, curve.name) == nullptr)
    return detail::err142("CurveMissing",
                          "curve=" + curve.name);
  BindState142 candidate = *state;
  for (curve141::Curve141& stored : candidate.library)
    if (stored.name == curve.name) stored = curve;
  return detail::commit142(state, std::move(candidate));
}

// Remove a stored curve. Bindings referencing it
// are kept and become named dangling rows; they
// are never cascade-deleted.
inline std::string remove_curve142(BindState142* state,
                                   const std::string& name) {
  if (state == nullptr)
    return detail::err142("NullTarget", "remove_curve");
  if (find_curve142(*state, name) == nullptr)
    return detail::err142("CurveMissing", "curve=" + name);
  BindState142 candidate = *state;
  candidate.library.erase(
      std::remove_if(candidate.library.begin(),
                     candidate.library.end(),
                     [&](const curve141::Curve141& curve) {
                       return curve.name == name;
                     }),
      candidate.library.end());
  return detail::commit142(state, std::move(candidate));
}

// ---- Binding edits (transactional) -----------------
// Bind an existing clip channel to an existing
// named curve. Binding to a curve that does not
// exist is refused here; dangling rows arise only
// from later removal of the curve / clip /
// channel, never from a typo at bind time.
inline std::string bind142(
    BindState142* state,
    const sequencer56::SequencerPanel& panel,
    std::uint64_t clip_id, const std::string& channel,
    const std::string& curve_name) {
  if (state == nullptr)
    return detail::err142("NullTarget", "bind");
  const std::string panel_error = panel.validate_panel();
  if (!panel_error.empty()) return panel_error;
  const std::string tag =
      detail::binding_tag142(clip_id, channel, curve_name);
  if (clip_id == 0)
    return detail::err142("BindingClipIdZero", tag);
  if (!detail::channel_name_ok142(channel))
    return detail::err142("ChannelNameInvalid", tag);
  const sequencer56::PanelClip* clip =
      panel.find_clip(clip_id);
  if (clip == nullptr)
    return detail::err142("ClipMissing", tag);
  if (clip->clip.channels.find(channel) ==
      clip->clip.channels.end())
    return detail::err142("ChannelMissing", tag);
  if (find_curve142(*state, curve_name) == nullptr)
    return detail::err142("CurveMissing", tag);
  if (const ChannelBinding142* existing =
          find_binding142(*state, clip_id, channel))
    return detail::err142(
        "AlreadyBound",
        tag + " bound_curve=" + existing->curve_name);
  const std::string locked =
      detail::check_not_locked142(panel, clip_id);
  if (!locked.empty()) return locked;
  if (state->bindings.size() >= kMaxBindings142)
    return detail::err142(
        "TooManyBindings",
        "bindings=" + std::to_string(state->bindings.size()));
  BindState142 candidate = *state;
  ChannelBinding142 binding;
  binding.clip_id = clip_id;
  binding.channel = channel;
  binding.curve_name = curve_name;
  candidate.bindings.push_back(binding);
  return detail::commit142(state, std::move(candidate));
}

// Unbind a channel; its legacy SeqKeys take over
// evaluation again. Works on dangling bindings
// (clip / channel / curve gone) so they can be
// cleaned up row by row.
inline std::string unbind142(
    BindState142* state,
    const sequencer56::SequencerPanel& panel,
    std::uint64_t clip_id, const std::string& channel) {
  if (state == nullptr)
    return detail::err142("NullTarget", "unbind");
  const ChannelBinding142* existing =
      find_binding142(*state, clip_id, channel);
  if (existing == nullptr)
    return detail::err142(
        "NotBound",
        detail::binding_tag142(clip_id, channel, ""));
  const std::string locked =
      detail::check_not_locked142(panel, clip_id);
  if (!locked.empty()) return locked;
  BindState142 candidate = *state;
  candidate.bindings.erase(
      std::remove_if(candidate.bindings.begin(),
                     candidate.bindings.end(),
                     [&](const ChannelBinding142& binding) {
                       return binding.clip_id == clip_id &&
                              binding.channel == channel;
                     }),
      candidate.bindings.end());
  return detail::commit142(state, std::move(candidate));
}

// Change which named curve a bound channel
// references. The binding row is the anchor, so
// rebinding also repairs a dangling-curve row;
// the new curve must exist.
inline std::string rebind142(
    BindState142* state,
    const sequencer56::SequencerPanel& panel,
    std::uint64_t clip_id, const std::string& channel,
    const std::string& curve_name) {
  if (state == nullptr)
    return detail::err142("NullTarget", "rebind");
  const std::string tag =
      detail::binding_tag142(clip_id, channel, curve_name);
  const ChannelBinding142* existing =
      find_binding142(*state, clip_id, channel);
  if (existing == nullptr)
    return detail::err142("NotBound", tag);
  if (existing->curve_name == curve_name)
    return detail::err142("AlreadyBoundToCurve", tag);
  if (find_curve142(*state, curve_name) == nullptr)
    return detail::err142("CurveMissing", tag);
  const std::string locked =
      detail::check_not_locked142(panel, clip_id);
  if (!locked.empty()) return locked;
  BindState142 candidate = *state;
  for (ChannelBinding142& binding : candidate.bindings)
    if (binding.clip_id == clip_id &&
        binding.channel == channel)
      binding.curve_name = curve_name;
  return detail::commit142(state, std::move(candidate));
}

// ---- Evaluation ------------------------------------
// One channel evaluated at a global time. A bound
// channel reads its named curve through curve141
// piecewise evaluation at clip-local time; an
// unbound channel reads its legacy SeqKeys. A
// dangling binding reports its named error and
// withholds the value (value_valid=false) instead
// of silently falling back to the legacy keys,
// which are still reported beside it.
struct ChannelEval142 {
  std::string error;  // named refusal / dangling
  bool bound = false;
  bool dangling = false;
  bool clip_active = false;  // t inside clip range
  bool track_muted = false;
  bool value_valid = false;
  double local_t = 0.0;   // t - clip.start_s
  double value = 0.0;     // curve or legacy value
  double weight = 0.0;    // clip fade weight at t
  bool has_legacy = false;
  double legacy_value = 0.0;
  std::string curve_name;  // bound curve, "" unbound
  std::string source;      // curve:<name>/legacy_keys/
                           // dangling:<name>/none
};

inline ChannelEval142 evaluate_channel142(
    const sequencer56::SequencerPanel& panel,
    const BindState142& state, std::uint64_t clip_id,
    const std::string& channel, double t) {
  ChannelEval142 out;
  out.source = "none";
  const std::string panel_error = panel.validate_panel();
  if (!panel_error.empty()) {
    out.error = panel_error;
    return out;
  }
  if (!std::isfinite(t)) {
    out.error = detail::err142(
        "EvalTimeNotFinite", "time=" + detail::num142(t));
    return out;
  }
  const ChannelBinding142* binding =
      find_binding142(state, clip_id, channel);
  out.bound = binding != nullptr;
  if (binding != nullptr) out.curve_name =
      binding->curve_name;
  const std::string tag = detail::binding_tag142(
      clip_id, channel, out.curve_name);
  const sequencer56::PanelClip* clip =
      panel.find_clip(clip_id);
  if (clip == nullptr) {
    out.dangling = out.bound;
    out.error = detail::err142(
        out.bound ? "DanglingClip" : "ClipMissing", tag);
    if (out.bound) out.source = "dangling:" +
                                out.curve_name;
    return out;
  }
  const sequencer56::PanelTrack* track =
      panel.find_track(clip->track_id);
  out.track_muted = track != nullptr && track->muted;
  out.local_t = t - clip->clip.start_s;
  out.clip_active =
      t >= clip->clip.start_s && t <= clip->clip.end_s;
  out.weight = clip->clip.weight_at(t);
  const auto channel_it = clip->clip.channels.find(channel);
  if (channel_it == clip->clip.channels.end()) {
    out.dangling = out.bound;
    out.error = detail::err142(
        out.bound ? "DanglingChannel" : "ChannelMissing",
        tag);
    if (out.bound) out.source = "dangling:" +
                                out.curve_name;
    return out;
  }
  double legacy = 0.0;
  out.has_legacy = wf::milestone::eval_channel(
      channel_it->second, out.local_t, legacy);
  out.legacy_value = legacy;
  if (!out.bound) {
    if (!out.has_legacy) {
      out.error = detail::err142("ChannelEmpty", tag);
      return out;
    }
    out.value = legacy;
    out.value_valid = true;
    out.source = "legacy_keys";
    return out;
  }
  const curve141::Curve141* curve =
      find_curve142(state, binding->curve_name);
  if (curve == nullptr) {
    out.dangling = true;
    out.error = detail::err142("DanglingCurve", tag);
    out.source = "dangling:" + out.curve_name;
    return out;
  }
  double value = 0.0;
  const std::string eval_error =
      curve141::evaluate141(*curve, out.local_t, &value);
  if (!eval_error.empty()) {
    out.error = eval_error;
    return out;
  }
  out.value = value;
  out.value_valid = true;
  out.source = "curve:" + out.curve_name;
  return out;
}

// One row per binding, in binding order, at a
// global time (the playhead in the section).
// Every binding produces exactly one row: a
// dangling reference is a named row, never a
// dropped one.
struct BindingRow142 {
  std::uint64_t clip_id = 0;
  std::string clip_name;  // "" when the clip is gone
  std::string channel;
  std::string curve_name;
  ChannelEval142 eval;
};

inline std::vector<BindingRow142> binding_rows142(
    const sequencer56::SequencerPanel& panel,
    const BindState142& state, double t) {
  std::vector<BindingRow142> rows;
  for (const ChannelBinding142& binding : state.bindings) {
    BindingRow142 row;
    row.clip_id = binding.clip_id;
    const sequencer56::PanelClip* clip =
        panel.find_clip(binding.clip_id);
    if (clip != nullptr) row.clip_name = clip->clip.name;
    row.channel = binding.channel;
    row.curve_name = binding.curve_name;
    row.eval = evaluate_channel142(panel, state,
                                   binding.clip_id,
                                   binding.channel, t);
    rows.push_back(row);
  }
  return rows;
}

inline std::size_t dangling_count142(
    const sequencer56::SequencerPanel& panel,
    const BindState142& state, double t) {
  std::size_t count = 0;
  for (const BindingRow142& row :
       binding_rows142(panel, state, t))
    if (row.eval.dangling) ++count;
  return count;
}

// Blended scalar for (kind, channel) at global t,
// mirroring M10 Sequencer::blended: clip fade
// weights normalize, muted tracks are excluded,
// bound channels read their curve141 curve and
// unbound channels their legacy keys. A dangling
// contributor is skipped and counted, never
// silently replaced by its legacy keys; when no
// contributor remains the result carries the
// first dangling name.
struct BlendedEval142 {
  std::string error;
  bool has_value = false;
  double value = 0.0;
  std::size_t contributors = 0;
  std::size_t dangling_skipped = 0;
};

inline BlendedEval142 evaluate_blended142(
    const sequencer56::SequencerPanel& panel,
    const BindState142& state,
    sequencer56::TrackKind kind,
    const std::string& channel, double t) {
  BlendedEval142 out;
  const std::string panel_error = panel.validate_panel();
  if (!panel_error.empty()) {
    out.error = panel_error;
    return out;
  }
  if (!std::isfinite(t)) {
    out.error = detail::err142(
        "EvalTimeNotFinite", "time=" + detail::num142(t));
    return out;
  }
  double sum = 0.0;
  double weight_sum = 0.0;
  std::string first_dangling;
  for (const sequencer56::PanelClip& clip : panel.clips()) {
    if (clip.clip.kind != kind) continue;
    if (clip.clip.channels.find(channel) ==
        clip.clip.channels.end())
      continue;
    const sequencer56::PanelTrack* track =
        panel.find_track(clip.track_id);
    if (track != nullptr && track->muted) continue;
    const double weight = clip.clip.weight_at(t);
    if (weight <= 0.0) continue;
    const ChannelEval142 eval = evaluate_channel142(
        panel, state, clip.id, channel, t);
    if (eval.dangling) {
      ++out.dangling_skipped;
      if (first_dangling.empty())
        first_dangling = eval.error;
      continue;
    }
    if (!eval.value_valid) continue;
    sum += weight * eval.value;
    weight_sum += weight;
    ++out.contributors;
  }
  if (weight_sum > 0.0) {
    out.has_value = true;
    out.value = sum / weight_sum;
    return out;
  }
  if (!first_dangling.empty()) out.error = first_dangling;
  return out;
}

inline std::string claim_real_gpu142() {
  return detail::err142("RealGpuNotVerified",
                        "curvebind142");
}

inline std::string describe142(
    const sequencer56::SequencerPanel& panel,
    const BindState142& state) {
  const double t = panel.playhead_s();
  std::string out = "curvebind142 curves=";
  out += std::to_string(state.library.size());
  out += " bindings=" + std::to_string(state.bindings.size());
  out += " dangling=" +
         std::to_string(dangling_count142(panel, state, t));
  out += " playhead=" + detail::num142(t);
  out += " registry=68 i18n=114 cjk_merge=359";
  out += " persistence=NOT_DONE";
  out += " clip_binding=BOUND";
  out += " real_window=NOT_VERIFIED";
  out += " real_click=NOT_VERIFIED";
  out += " gpu=NOT_VERIFIED";
  return out;
}

// ---- Section render ------------------------------
// English copy matching the Sequencer panel;
// drawn inside draw_sequencer below the curve141
// section. Controls edit through the transactional
// API above; the rows table draws the post-edit
// bindings evaluated at the panel playhead, with
// dangling references as named rows.

struct Probe142 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t curve_count = 0;
  std::size_t binding_count = 0;
  std::size_t dangling_count = 0;
  std::vector<BindingRow142> rows;
  std::uint64_t ui_clip_id = 0;
  std::string ui_channel;
  std::string ui_curve;
  double playhead_s = 0.0;
};

struct SectionResult142 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t dangling_rows = 0;
};

namespace detail {
inline void apply_edit142(BindState142* state,
                          const std::string& error,
                          const std::string& status) {
  state->last_error = error;
  if (error.empty()) state->last_status = status;
}
}  // namespace detail

inline SectionResult142 render_section142(
    BindState142* state,
    curve141::CurveState141* curve_state,
    sequencer56::SequencerPanel* panel,
    Probe142* probe = nullptr) {
  SectionResult142 result;
  Probe142 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe142();
  if (state == nullptr || curve_state == nullptr ||
      panel == nullptr) {
    result.error =
        detail::err142("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title =
      "Curve channel binding (clip channel -> curve)";
  probe->playhead_s = panel->playhead_s();

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Curve channel binding (clip channel -> curve)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Sequencer; persistence NOT_DONE; "
      "real window NOT_VERIFIED)");

  // Resolve the UI selection against what exists
  // now; a stale selection falls back to the first
  // entry instead of pointing at nothing.
  const sequencer56::PanelClip* ui_clip =
      panel->find_clip(state->ui_clip_id);
  if (ui_clip == nullptr && !panel->clips().empty())
    ui_clip = &panel->clips().front();
  std::string ui_channel = state->ui_channel;
  if (ui_clip != nullptr &&
      ui_clip->clip.channels.find(ui_channel) ==
          ui_clip->clip.channels.end()) {
    ui_channel = ui_clip->clip.channels.empty()
                     ? std::string()
                     : ui_clip->clip.channels.begin()->first;
  }
  std::string ui_curve = state->ui_curve;
  if (find_curve142(*state, ui_curve) == nullptr)
    ui_curve = state->library.empty()
                   ? std::string()
                   : state->library.front().name;
  probe->ui_clip_id = ui_clip != nullptr ? ui_clip->id : 0;
  probe->ui_channel = ui_channel;
  probe->ui_curve = ui_curve;

  // Library row: stored curve combo plus store /
  // replace / load / remove against the curve141
  // editor curve above.
  ImGui::TextUnformatted("Curve library");
  ImGui::SameLine();
  ImGui::TextDisabled("(%zu stored)", state->library.size());
  ImGui::SetNextItemWidth(220.0f);
  if (ImGui::BeginCombo(
          "##curvebind142_curve",
          ui_curve.empty() ? "(no stored curve)"
                           : ui_curve.c_str())) {
    for (const curve141::Curve141& curve : state->library) {
      if (ImGui::Selectable(curve.name.c_str(),
                            curve.name == ui_curve))
        state->ui_curve = curve.name;
    }
    ImGui::EndCombo();
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Store editor curve")) {
    detail::apply_edit142(
        state, add_curve142(state, curve_state->curve),
        "stored curve " + curve_state->curve.name);
    if (state->last_error.empty())
      state->ui_curve = curve_state->curve.name;
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Replace stored")) {
    detail::apply_edit142(
        state, replace_curve142(state, curve_state->curve),
        "replaced curve " + curve_state->curve.name);
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Load into editor")) {
    const curve141::Curve141* stored =
        find_curve142(*state, ui_curve);
    if (stored == nullptr) {
      detail::apply_edit142(
          state,
          detail::err142("CurveMissing",
                         "curve=" + ui_curve),
          "");
    } else {
      detail::apply_edit142(
          state,
          curve141::load_text141(
              curve_state, curve141::serialize141(*stored)),
          "loaded curve " + ui_curve + " into editor");
    }
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Remove stored")) {
    detail::apply_edit142(
        state, remove_curve142(state, ui_curve),
        "removed curve " + ui_curve +
            " (bindings to it dangle by name)");
  }

  // Bind row: clip / channel / curve selection and
  // bind / rebind / unbind through the
  // transactional API; refusals stand by name.
  char clip_label[256];
  if (ui_clip != nullptr) {
    std::snprintf(clip_label, sizeof(clip_label),
                  "#%llu %s [%s] %.2f..%.2fs",
                  static_cast<unsigned long long>(ui_clip->id),
                  ui_clip->clip.name.c_str(),
                  sequencer56::track_kind_name(
                      ui_clip->clip.kind),
                  ui_clip->clip.start_s,
                  ui_clip->clip.end_s);
  } else {
    std::snprintf(clip_label, sizeof(clip_label),
                  "(no clips)");
  }
  ImGui::SetNextItemWidth(300.0f);
  if (ImGui::BeginCombo("##curvebind142_clip", clip_label)) {
    for (const sequencer56::PanelClip& clip :
         panel->clips()) {
      char label[256];
      std::snprintf(label, sizeof(label),
                    "#%llu %s [%s] %.2f..%.2fs",
                    static_cast<unsigned long long>(clip.id),
                    clip.clip.name.c_str(),
                    sequencer56::track_kind_name(
                        clip.clip.kind),
                    clip.clip.start_s, clip.clip.end_s);
      ImGui::PushID(static_cast<int>(clip.id & 0x7fffffffu));
      if (ImGui::Selectable(
              label, ui_clip != nullptr &&
                         clip.id == ui_clip->id)) {
        state->ui_clip_id = clip.id;
        state->ui_channel.clear();
      }
      ImGui::PopID();
    }
    ImGui::EndCombo();
  }
  ImGui::SameLine();
  ImGui::SetNextItemWidth(180.0f);
  if (ImGui::BeginCombo(
          "##curvebind142_channel",
          ui_channel.empty() ? "(no channel)"
                             : ui_channel.c_str())) {
    if (ui_clip != nullptr) {
      for (const auto& entry : ui_clip->clip.channels) {
        if (ImGui::Selectable(entry.first.c_str(),
                              entry.first == ui_channel))
          state->ui_channel = entry.first;
      }
    }
    ImGui::EndCombo();
  }
  ImGui::SameLine();
  const std::uint64_t bind_clip_id =
      ui_clip != nullptr ? ui_clip->id : 0;
  if (ImGui::SmallButton("Bind")) {
    detail::apply_edit142(
        state,
        bind142(state, *panel, bind_clip_id, ui_channel,
                ui_curve),
        "bound clip " + std::to_string(bind_clip_id) +
            " channel " + ui_channel + " -> " + ui_curve);
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Rebind")) {
    detail::apply_edit142(
        state,
        rebind142(state, *panel, bind_clip_id, ui_channel,
                  ui_curve),
        "rebound clip " + std::to_string(bind_clip_id) +
            " channel " + ui_channel + " -> " + ui_curve);
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Unbind")) {
    detail::apply_edit142(
        state,
        unbind142(state, *panel, bind_clip_id, ui_channel),
        "unbound clip " + std::to_string(bind_clip_id) +
            " channel " + ui_channel +
            " (legacy keys evaluate again)");
  }
  if (ui_clip != nullptr && !ui_channel.empty()) {
    const ChannelEval142 eval = evaluate_channel142(
        *panel, *state, bind_clip_id, ui_channel,
        panel->playhead_s());
    if (eval.value_valid) {
      ImGui::Text(
          "Playhead %.3fs: %s = %.6g (source %s, local "
          "%.3fs%s)",
          panel->playhead_s(), ui_channel.c_str(),
          eval.value, eval.source.c_str(), eval.local_t,
          eval.clip_active ? "" : ", clip inactive");
    } else {
      ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f),
                         "Playhead %.3fs: %s",
                         panel->playhead_s(),
                         eval.error.c_str());
    }
    if (eval.has_legacy)
      ImGui::TextDisabled(
          "legacy SeqKey value at playhead: %.6g%s",
          eval.legacy_value,
          eval.bound ? " (bound curve overrides)" : "");
  }

  // Binding rows at the playhead; dangling rows
  // stay, named, with the value withheld.
  const std::vector<BindingRow142> rows =
      binding_rows142(*panel, *state, panel->playhead_s());
  probe->rows = rows;
  probe->curve_count = state->library.size();
  probe->binding_count = state->bindings.size();
  if (rows.empty()) {
    ImGui::TextDisabled(
        "No channel bindings; channels evaluate "
        "their legacy SeqKeys");
  } else if (ImGui::BeginTable(
                 "##curvebind142_rows", 6,
                 ImGuiTableFlags_Borders |
                     ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn(
        "Clip", ImGuiTableColumnFlags_WidthFixed, 210.0f);
    ImGui::TableSetupColumn(
        "Channel", ImGuiTableColumnFlags_WidthFixed, 110.0f);
    ImGui::TableSetupColumn(
        "Curve", ImGuiTableColumnFlags_WidthFixed, 110.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableSetupColumn("Playhead value",
                            ImGuiTableColumnFlags_WidthFixed,
                            130.0f);
    ImGui::TableSetupColumn(
        "Action", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableHeadersRow();
    for (const BindingRow142& row : rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      if (row.clip_name.empty())
        ImGui::Text("#%llu (gone)",
                    static_cast<unsigned long long>(
                        row.clip_id));
      else
        ImGui::Text("#%llu %s",
                    static_cast<unsigned long long>(
                        row.clip_id),
                    row.clip_name.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.channel.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::TextUnformatted(row.curve_name.c_str());
      ImGui::TableSetColumnIndex(3);
      if (row.eval.dangling) {
        ++result.dangling_rows;
        ImGui::PushStyleColor(ImGuiCol_Text,
                              ImVec4(1.0f, 0.45f, 0.4f,
                                     1.0f));
        ImGui::TextWrapped("%s", row.eval.error.c_str());
        ImGui::PopStyleColor();
      } else if (row.eval.value_valid) {
        ImGui::TextColored(
            ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "bound%s",
            row.eval.clip_active ? "" : " (clip inactive)");
      } else {
        ImGui::PushStyleColor(ImGuiCol_Text,
                              ImVec4(1.0f, 0.8f, 0.4f,
                                     1.0f));
        ImGui::TextWrapped("%s", row.eval.error.c_str());
        ImGui::PopStyleColor();
      }
      ImGui::TableSetColumnIndex(4);
      if (row.eval.value_valid)
        ImGui::Text("%.6g", row.eval.value);
      else
        ImGui::TextDisabled("-");
      ImGui::TableSetColumnIndex(5);
      ImGui::PushID(row.channel.c_str());
      ImGui::PushID(static_cast<int>(row.clip_id &
                                     0x7fffffffu));
      if (ImGui::SmallButton("Unbind")) {
        detail::apply_edit142(
            state,
            unbind142(state, *panel, row.clip_id,
                      row.channel),
            "unbound clip " + std::to_string(row.clip_id) +
                " channel " + row.channel);
      }
      ImGui::PopID();
      ImGui::PopID();
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }
  probe->dangling_count = result.dangling_rows;

  if (!state->last_error.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.45f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", state->last_error.c_str());
    ImGui::PopStyleColor();
  } else if (!state->last_status.empty()) {
    ImGui::TextDisabled("%s", state->last_status.c_str());
  }
  probe->footer = describe142(*panel, *state);
  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::curvebind142
