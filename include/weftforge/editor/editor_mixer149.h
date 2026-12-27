#pragma once

// Shuttleforge editor step: audio mixer console
// upgrade data layer (one-hundred-forty-ninth cut
// B group, 2026-12-27). The Audio panel (panels78
// draw_audio over audio60) authors a mixer bus tree
// with volume / mute / solo and spatial sources,
// but it has no bus kinds (master / music / sfx /
// voice / ambience / ui), no ducking (a trigger bus
// such as voice pushing a target bus such as music
// down by a named amount over attack / hold /
// release), and no meter maths (peak / RMS / crest
// of a sample block). This cut adds that data layer
// as a section of the existing Audio panel, below
// the audio60 editor: it is not a new panel, it is
// not registered, the panel registry stays 68 and
// the i18n table stays 114; the section copy is
// English matching the panel, so the CJK atlas
// merge (359) ripple is zero. editor_app.cpp is
// unchanged (reached through the existing audio
// dispatch; the mixer state lives in panels78
// AudioState).
//
// Model: authored buses (unique id, kind master /
// music / sfx / voice / ambience / ui / custom,
// parent forming one tree under the single master
// root, gain in dB, mute, solo, and an authored
// preview level used only to evaluate ducking and
// draw meter bars) and authored ducking rules
// (unique id, trigger bus, target bus, threshold
// dB, reduction dB, attack / hold / release ms,
// enabled). load_demo149 seeds a disclosed authored
// example: voice ducks music and ambience, sfx
// would duck music above a higher threshold, an
// ambience<->sfx rule pair forms a ducking cycle,
// one rule triggers itself, one rule references a
// removed legacy bus, and the ui bus gain is out
// of range. No audio is played, recorded or
// metered from a device: every level is authored
// data or a pure function of supplied samples.
//
// Diagnostics are not structural invalidity: a
// state carrying diagnostics still validates
// structurally, so they can be inspected and healed
// one edit at a time. Named kinds: GainOutOfRange
// (finite bus gain outside -80..+12 dB),
// MutedSolo (one bus both muted and soloed),
// SelfDucking (trigger == target), DuckingCycle
// (two enabled rules ducking each other) and
// OrphanRule (trigger or target bus missing; the
// rule row is kept and named, never silently
// reassigned). Ducking evaluation excludes orphan,
// self and cycle rules and discloses the exclusion;
// disabled rules never fire. Instant evaluation
// takes the largest active reduction per bus node
// (sidechain max, not a sum), and a descendant
// inherits the ducking of every ancestor node.
// simulate_ducking149 steps one rule over authored
// trigger levels with linear attack / hold /
// release ramps. Meter maths is pure:
// meter149 peak / RMS / crest / DC / clipped count
// over a sample block (empty or non-finite input
// withheld by name, silence floored at -120 dB and
// disclosed), linear_to_db149, meter_fraction149
// for bar drawing, peak_decay149 ballistics and a
// deterministic synth_sine149 preview source.
//
// Every edit is transactional: add / remove /
// rename bus (removal with children refused, rules
// referencing a removed bus become orphan rows in
// the same transaction, rename rewrites parent and
// rule references, adopting an orphan rule's bus id
// by rename refused), set parent / kind / gain /
// muted / solo / preview level, add / remove rule,
// set rule trigger / target / threshold /
// reduction / attack / hold / release / enabled,
// load demo and clear validate a candidate state
// whole and commit only on success. Edits never
// create a new diagnostic: an out-of-range gain, a
// muted+solo bus, a self / cycle / orphan rule is
// refused by that diagnostic's name (pre-existing
// authored diagnostics stand named until healed;
// healing one is never blocked by another). A named
// refusal (duplicate or missing bus / rule, master
// root removal or reparenting, bus in use, orphan
// adoption, illegal parameter, capacity, null)
// leaves the state byte-identical (serialize149).
// Serialization is strict text with a strict
// parser: malformed input is refused by name and
// the target state is untouched. A serialized
// orphan rule and a serialized out-of-range gain
// round-trip as the named diagnostics they are.
//
// Honest gaps: real audio output and listening
// judgement NOT_DONE (no device is opened, nothing
// is played, quality is the owner's call and is not
// self-judged here), mixer persistence to disk or
// project files NOT_DONE (serialize149 is a
// canonical in-memory text form, not a saved format
// wired to files); real window, real click/drag
// and GPU rendering NOT_VERIFIED (headless injected
// ImGui IO + CPU rasterisation only). A3 is not
// authorized and no AiPolicy is widened here.
// Header-only; needs the vendored ImGui include
// path for the section render.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"

namespace wf::editor::mixer149 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInAudioPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRealAudioOutputDone = false;
inline constexpr bool kListeningJudged = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredMixerOnly = true;
inline constexpr std::size_t kAppPanelCount149 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxBuses149 = 64;
inline constexpr std::size_t kMaxRules149 = 128;
inline constexpr std::size_t kMaxBusDepth149 = 8;
inline constexpr std::size_t kMaxIdLen149 = 64;
inline constexpr double kMinGainDb149 = -80.0;
inline constexpr double kMaxGainDb149 = 12.0;
inline constexpr double kMinThresholdDb149 = -80.0;
inline constexpr double kMaxThresholdDb149 = 0.0;
inline constexpr double kMaxReductionDb149 = 60.0;
inline constexpr double kMaxAttackMs149 = 5000.0;
inline constexpr double kMaxHoldMs149 = 5000.0;
inline constexpr double kMaxReleaseMs149 = 10000.0;
inline constexpr double kMeterFloorDb149 = -120.0;
inline constexpr std::size_t kMaxSynthSamples149 = 262144;
inline constexpr const char* kMasterBus149 = "master";

enum class BusKind149 {
  Master,
  Music,
  Sfx,
  Voice,
  Ambience,
  Ui,
  Custom
};
enum class DiagnosticKind149 {
  GainOutOfRange,
  MutedSolo,
  SelfDucking,
  DuckingCycle,
  OrphanRule
};

inline const char* bus_kind_name149(BusKind149 kind) {
  switch (kind) {
    case BusKind149::Master: return "master";
    case BusKind149::Music: return "music";
    case BusKind149::Sfx: return "sfx";
    case BusKind149::Voice: return "voice";
    case BusKind149::Ambience: return "ambience";
    case BusKind149::Ui: return "ui";
    case BusKind149::Custom: return "custom";
  }
  return "unknown";
}
inline bool bus_kind_from_name149(const std::string& name,
                                  BusKind149* kind) {
  if (name == "master")
    *kind = BusKind149::Master;
  else if (name == "music")
    *kind = BusKind149::Music;
  else if (name == "sfx")
    *kind = BusKind149::Sfx;
  else if (name == "voice")
    *kind = BusKind149::Voice;
  else if (name == "ambience")
    *kind = BusKind149::Ambience;
  else if (name == "ui")
    *kind = BusKind149::Ui;
  else if (name == "custom")
    *kind = BusKind149::Custom;
  else
    return false;
  return true;
}
inline const char* diagnostic_kind_name149(
    DiagnosticKind149 kind) {
  switch (kind) {
    case DiagnosticKind149::GainOutOfRange:
      return "GainOutOfRange";
    case DiagnosticKind149::MutedSolo: return "MutedSolo";
    case DiagnosticKind149::SelfDucking:
      return "SelfDucking";
    case DiagnosticKind149::DuckingCycle:
      return "DuckingCycle";
    case DiagnosticKind149::OrphanRule: return "OrphanRule";
  }
  return "unknown";
}

namespace detail {
inline std::string err149(const char* name,
                          const std::string& detail) {
  std::string out = "Mixer149";
  out += name;
  if (!detail.empty()) out += ":" + detail;
  return out;
}
inline bool id_ok149(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLen149 || id == "-")
    return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline std::string num149(double value) {
  char buffer[40];
  std::snprintf(buffer, sizeof(buffer), "%.6g", value);
  return buffer;
}
inline std::string num_exact149(double value) {
  char buffer[40];
  std::snprintf(buffer, sizeof(buffer), "%.17g", value);
  return buffer;
}
inline bool contains149(const std::vector<std::string>& ids,
                        const std::string& id) {
  for (const std::string& entry : ids)
    if (entry == id) return true;
  return false;
}
inline std::string join149(
    const std::vector<std::string>& ids) {
  std::string out;
  for (const std::string& id : ids) {
    if (!out.empty()) out += ",";
    out += id;
  }
  return out;
}
}  // namespace detail

// ---- State -----------------------------------------
struct Bus149 {
  std::string id;
  BusKind149 kind = BusKind149::Custom;
  std::string parent_id;  // empty = master root
  // Finite gain outside -80..+12 dB is a named
  // diagnostic, not structural invalidity; edits
  // refuse to create one.
  double gain_db = 0.0;
  bool muted = false;
  bool solo = false;
  // Authored preview signal level (dBFS) used only
  // to evaluate ducking and draw meter bars; no
  // device is metered.
  double preview_level_db = -18.0;
  bool operator==(const Bus149& other) const {
    return id == other.id && kind == other.kind &&
           parent_id == other.parent_id &&
           gain_db == other.gain_db &&
           muted == other.muted && solo == other.solo &&
           preview_level_db == other.preview_level_db;
  }
};

struct Rule149 {
  std::string id;
  std::string trigger_bus;  // may name a removed bus
  std::string target_bus;   // (orphan row, kept named)
  double threshold_db = -20.0;   // -80..0
  double reduction_db = 12.0;    // (0..60]
  double attack_ms = 50.0;       // 0..5000, 0 = instant
  double hold_ms = 0.0;          // 0..5000
  double release_ms = 400.0;     // 0..10000, 0 = instant
  bool enabled = true;
  bool operator==(const Rule149& other) const {
    return id == other.id &&
           trigger_bus == other.trigger_bus &&
           target_bus == other.target_bus &&
           threshold_db == other.threshold_db &&
           reduction_db == other.reduction_db &&
           attack_ms == other.attack_ms &&
           hold_ms == other.hold_ms &&
           release_ms == other.release_ms &&
           enabled == other.enabled;
  }
};

struct State149 {
  std::vector<Bus149> buses;
  std::vector<Rule149> rules;
  bool authored_only = true;
  // UI-only, excluded from serialization.
  std::string last_error;
  std::string last_status;
  std::string query_target = "music";
  float query_trigger_level_db = -12.0f;
};

inline State149 make_default_state149() {
  State149 state;
  Bus149 master;
  master.id = kMasterBus149;
  master.kind = BusKind149::Master;
  master.gain_db = 0.0;
  master.preview_level_db = -9.0;
  state.buses.push_back(master);
  return state;
}

inline const Bus149* find_bus149(const State149& state,
                                 const std::string& id) {
  for (const Bus149& bus : state.buses)
    if (bus.id == id) return &bus;
  return nullptr;
}
inline const Rule149* find_rule149(const State149& state,
                                   const std::string& id) {
  for (const Rule149& rule : state.rules)
    if (rule.id == id) return &rule;
  return nullptr;
}
// Depth of a bus (master root = 0), or -1 when the
// bus or an ancestor is missing: withheld.
inline int bus_depth149(const State149& state,
                        const std::string& id) {
  const Bus149* cur = find_bus149(state, id);
  if (cur == nullptr) return -1;
  int depth = 0;
  while (!cur->parent_id.empty()) {
    cur = find_bus149(state, cur->parent_id);
    if (cur == nullptr) return -1;
    if (++depth > static_cast<int>(kMaxBuses149)) return -1;
  }
  return depth;
}
inline bool gain_legal149(double gain_db) {
  return std::isfinite(gain_db) &&
         gain_db >= kMinGainDb149 &&
         gain_db <= kMaxGainDb149;
}

// ---- Structural validation -------------------------
// Structural validity only: diagnostics (out-of-range
// gain, muted+solo, self / cycle / orphan ducking)
// do not fail validation, so an authored mixer
// carrying them can be inspected and healed one
// edit at a time.
inline std::string validate_state149(const State149& state) {
  if (!state.authored_only)
    return detail::err149("AuthoredOnlyRequired", "state");
  if (state.buses.empty() ||
      state.buses.size() > kMaxBuses149)
    return detail::err149(
        "BusCountInvalid",
        "buses=" + std::to_string(state.buses.size()) +
            ":max=" + std::to_string(kMaxBuses149));
  if (state.rules.size() > kMaxRules149)
    return detail::err149(
        "RuleCountInvalid",
        "rules=" + std::to_string(state.rules.size()) +
            ":max=" + std::to_string(kMaxRules149));
  std::size_t roots = 0;
  for (std::size_t i = 0; i < state.buses.size(); ++i) {
    const Bus149& bus = state.buses[i];
    if (!detail::id_ok149(bus.id))
      return detail::err149("BusIdInvalid", "id=" + bus.id);
    const std::string where = "id=" + bus.id;
    if (!bus.parent_id.empty() &&
        !detail::id_ok149(bus.parent_id))
      return detail::err149("BusParentInvalid",
                            where + ":parent=" +
                                bus.parent_id);
    if (bus.parent_id == bus.id)
      return detail::err149("BusParentSelf", where);
    if (bus.parent_id.empty()) {
      ++roots;
      if (bus.kind != BusKind149::Master)
        return detail::err149(
            "RootKindNotMaster",
            where + ":kind=" + bus_kind_name149(bus.kind));
    } else if (bus.kind == BusKind149::Master) {
      return detail::err149("MasterKindNotRoot", where);
    }
    if (!std::isfinite(bus.gain_db))
      return detail::err149("GainNotFinite", where);
    if (!std::isfinite(bus.preview_level_db) ||
        bus.preview_level_db < kMinGainDb149 ||
        bus.preview_level_db > kMaxGainDb149)
      return detail::err149(
          "PreviewLevelOutOfRange",
          where + ":value=" +
              detail::num149(bus.preview_level_db) +
              ":range=" + detail::num149(kMinGainDb149) +
              ".." + detail::num149(kMaxGainDb149));
    for (std::size_t j = i + 1; j < state.buses.size(); ++j)
      if (state.buses[j].id == bus.id)
        return detail::err149("DuplicateBus", where);
  }
  if (roots != 1)
    return detail::err149("RootCountInvalid",
                          "roots=" + std::to_string(roots));
  for (const Bus149& bus : state.buses) {
    if (!bus.parent_id.empty() &&
        find_bus149(state, bus.parent_id) == nullptr)
      return detail::err149("BusParentDangling",
                            "id=" + bus.id + ":parent=" +
                                bus.parent_id);
    const int depth = bus_depth149(state, bus.id);
    if (depth < 0)
      return detail::err149("BusParentCycle", "id=" + bus.id);
    if (depth > static_cast<int>(kMaxBusDepth149))
      return detail::err149(
          "BusTooDeep", "id=" + bus.id + ":depth=" +
                            std::to_string(depth) +
                            ":max=" +
                            std::to_string(kMaxBusDepth149));
  }
  for (std::size_t i = 0; i < state.rules.size(); ++i) {
    const Rule149& rule = state.rules[i];
    if (!detail::id_ok149(rule.id))
      return detail::err149("RuleIdInvalid", "id=" + rule.id);
    const std::string where = "id=" + rule.id;
    if (!detail::id_ok149(rule.trigger_bus) ||
        !detail::id_ok149(rule.target_bus))
      return detail::err149("RuleBusInvalid",
                            where + ":trigger=" +
                                rule.trigger_bus +
                                ":target=" + rule.target_bus);
    if (!std::isfinite(rule.threshold_db) ||
        rule.threshold_db < kMinThresholdDb149 ||
        rule.threshold_db > kMaxThresholdDb149)
      return detail::err149(
          "ThresholdOutOfRange",
          where + ":value=" +
              detail::num149(rule.threshold_db) +
              ":range=" +
              detail::num149(kMinThresholdDb149) + ".." +
              detail::num149(kMaxThresholdDb149));
    if (!std::isfinite(rule.reduction_db) ||
        rule.reduction_db <= 0.0 ||
        rule.reduction_db > kMaxReductionDb149)
      return detail::err149(
          "ReductionOutOfRange",
          where + ":value=" +
              detail::num149(rule.reduction_db) +
              ":range=(0.." +
              detail::num149(kMaxReductionDb149) + "]");
    if (!std::isfinite(rule.attack_ms) ||
        rule.attack_ms < 0.0 ||
        rule.attack_ms > kMaxAttackMs149)
      return detail::err149(
          "AttackOutOfRange",
          where + ":value=" + detail::num149(rule.attack_ms) +
              ":range=0.." + detail::num149(kMaxAttackMs149));
    if (!std::isfinite(rule.hold_ms) || rule.hold_ms < 0.0 ||
        rule.hold_ms > kMaxHoldMs149)
      return detail::err149(
          "HoldOutOfRange",
          where + ":value=" + detail::num149(rule.hold_ms) +
              ":range=0.." + detail::num149(kMaxHoldMs149));
    if (!std::isfinite(rule.release_ms) ||
        rule.release_ms < 0.0 ||
        rule.release_ms > kMaxReleaseMs149)
      return detail::err149(
          "ReleaseOutOfRange",
          where + ":value=" +
              detail::num149(rule.release_ms) + ":range=0.." +
              detail::num149(kMaxReleaseMs149));
    for (std::size_t j = i + 1; j < state.rules.size(); ++j) {
      if (state.rules[j].id == rule.id)
        return detail::err149("DuplicateRule", where);
      if (state.rules[j].trigger_bus == rule.trigger_bus &&
          state.rules[j].target_bus == rule.target_bus)
        return detail::err149(
            "DuplicateDuckingPair",
            where + ":trigger=" + rule.trigger_bus +
                ":target=" + rule.target_bus +
                ":other=" + state.rules[j].id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic149 {
  DiagnosticKind149 kind = DiagnosticKind149::OrphanRule;
  std::string bus_id;    // gain / muted-solo rows
  std::string rule_id;   // ducking rows (first rule)
  std::string other_rule_id;  // cycle partner
  std::string trigger_bus;
  std::string target_bus;
  std::string detail;
};

namespace detail {
inline Diagnostic149 make_diagnostic149(
    DiagnosticKind149 kind, const std::string& bus_id,
    const std::string& rule_id,
    const std::string& other_rule_id,
    const std::string& trigger_bus,
    const std::string& target_bus,
    const std::string& detail) {
  Diagnostic149 out;
  out.kind = kind;
  out.bus_id = bus_id;
  out.rule_id = rule_id;
  out.other_rule_id = other_rule_id;
  out.trigger_bus = trigger_bus;
  out.target_bus = target_bus;
  out.detail = err149(diagnostic_kind_name149(kind), detail);
  return out;
}
inline bool rule_orphan149(const State149& state,
                           const Rule149& rule) {
  return find_bus149(state, rule.trigger_bus) == nullptr ||
         find_bus149(state, rule.target_bus) == nullptr;
}
inline bool rule_self149(const Rule149& rule) {
  return rule.trigger_bus == rule.target_bus;
}
// The enabled reverse rule that closes a ducking
// cycle with this one, or nullptr. A cycle needs
// both rules enabled; disabling either heals it.
inline const Rule149* cycle_partner149(
    const State149& state, const Rule149& rule) {
  if (!rule.enabled || rule_self149(rule) ||
      rule_orphan149(state, rule))
    return nullptr;
  for (const Rule149& other : state.rules)
    if (other.id != rule.id && other.enabled &&
        other.trigger_bus == rule.target_bus &&
        other.target_bus == rule.trigger_bus)
      return &other;
  return nullptr;
}
inline bool rule_excluded149(const State149& state,
                             const Rule149& rule) {
  return rule_orphan149(state, rule) || rule_self149(rule) ||
         cycle_partner149(state, rule) != nullptr;
}
}  // namespace detail

inline std::vector<Diagnostic149> diagnostics149(
    const State149& state) {
  std::vector<Diagnostic149> out;
  for (const Bus149& bus : state.buses) {
    if (!gain_legal149(bus.gain_db))
      out.push_back(detail::make_diagnostic149(
          DiagnosticKind149::GainOutOfRange, bus.id, "", "",
          "", "",
          "bus=" + bus.id + ":gain_db=" +
              detail::num149(bus.gain_db) + ":range=" +
              detail::num149(kMinGainDb149) + ".." +
              detail::num149(kMaxGainDb149)));
    if (bus.muted && bus.solo)
      out.push_back(detail::make_diagnostic149(
          DiagnosticKind149::MutedSolo, bus.id, "", "", "",
          "", "bus=" + bus.id));
  }
  for (const Rule149& rule : state.rules) {
    if (detail::rule_orphan149(state, rule)) {
      const bool trigger_missing =
          find_bus149(state, rule.trigger_bus) == nullptr;
      const bool target_missing =
          find_bus149(state, rule.target_bus) == nullptr;
      std::string missing;
      if (trigger_missing) missing += "trigger";
      if (trigger_missing && target_missing) missing += ",";
      if (target_missing) missing += "target";
      out.push_back(detail::make_diagnostic149(
          DiagnosticKind149::OrphanRule, "", rule.id, "",
          rule.trigger_bus, rule.target_bus,
          "rule=" + rule.id + ":trigger=" + rule.trigger_bus +
              ":target=" + rule.target_bus +
              ":missing=" + missing));
    } else if (detail::rule_self149(rule)) {
      out.push_back(detail::make_diagnostic149(
          DiagnosticKind149::SelfDucking, "", rule.id, "",
          rule.trigger_bus, rule.target_bus,
          "rule=" + rule.id + ":bus=" + rule.trigger_bus));
    }
  }
  // One cycle diagnostic per unordered rule pair.
  for (const Rule149& rule : state.rules) {
    const Rule149* partner =
        detail::cycle_partner149(state, rule);
    if (partner != nullptr && rule.id < partner->id)
      out.push_back(detail::make_diagnostic149(
          DiagnosticKind149::DuckingCycle, "", rule.id,
          partner->id, rule.trigger_bus, rule.target_bus,
          "rules=" + rule.id + "," + partner->id +
              ":buses=" + rule.trigger_bus + "<->" +
              rule.target_bus));
  }
  return out;
}
inline std::size_t diagnostic_count149(const State149& state) {
  return diagnostics149(state).size();
}

// Audibility under mute/solo, like audio60: a muted
// bus or ancestor silences the branch; when any bus
// is soloed, only soloed buses, their ancestors and
// their descendants stay audible.
inline bool bus_audible149(const State149& state,
                           const std::string& id) {
  const Bus149* bus = find_bus149(state, id);
  if (bus == nullptr) return false;
  bool any_solo = false;
  for (const Bus149& entry : state.buses)
    if (entry.solo) any_solo = true;
  const Bus149* cur = bus;
  bool self_or_ancestor_solo = false;
  while (cur != nullptr) {
    if (cur->muted) return false;
    if (cur->solo) self_or_ancestor_solo = true;
    if (cur->parent_id.empty()) break;
    cur = find_bus149(state, cur->parent_id);
  }
  if (!any_solo || self_or_ancestor_solo) return true;
  for (const Bus149& entry : state.buses) {
    if (!entry.solo) continue;
    const Bus149* walk = &entry;
    while (walk != nullptr && !walk->parent_id.empty()) {
      walk = find_bus149(state, walk->parent_id);
      if (walk != nullptr && walk->id == id) return true;
    }
  }
  return false;
}

// ---- Ducking evaluation ----------------------------
using LevelMap149 =
    std::vector<std::pair<std::string, double>>;

inline LevelMap149 preview_levels149(const State149& state) {
  LevelMap149 levels;
  for (const Bus149& bus : state.buses)
    levels.push_back(
        std::make_pair(bus.id, bus.preview_level_db));
  return levels;
}

struct DuckingQuery149 {
  bool known = false;
  std::string status;
  std::string target_bus;
  // Largest active reduction on this bus node alone
  // (sidechain max, not a sum across rules).
  double reduction_db = 0.0;
  std::vector<std::string> active_rule_ids;
  std::vector<std::string> excluded_rule_ids;
};

// Instant ducking on one bus node from authored
// trigger levels. A missing target, a level for an
// unknown bus, a duplicate level or a non-finite
// level withholds by name; a trigger bus with no
// supplied level simply does not fire (disclosed
// in status only when nothing fired). Orphan, self
// and cycle rules are excluded and named.
inline DuckingQuery149 ducking_for_bus149(
    const State149& state, const std::string& target_bus,
    const LevelMap149& levels) {
  DuckingQuery149 query;
  query.target_bus = target_bus;
  if (find_bus149(state, target_bus) == nullptr) {
    query.status =
        detail::err149("BusUnknown", "id=" + target_bus);
    return query;
  }
  for (std::size_t i = 0; i < levels.size(); ++i) {
    if (find_bus149(state, levels[i].first) == nullptr) {
      query.status = detail::err149(
          "LevelBusUnknown", "id=" + levels[i].first);
      return query;
    }
    if (!std::isfinite(levels[i].second)) {
      query.status = detail::err149(
          "LevelNotFinite", "id=" + levels[i].first);
      return query;
    }
    for (std::size_t j = i + 1; j < levels.size(); ++j)
      if (levels[j].first == levels[i].first) {
        query.status = detail::err149(
            "LevelDuplicate", "id=" + levels[i].first);
        return query;
      }
  }
  for (const Rule149& rule : state.rules) {
    if (rule.target_bus != target_bus) continue;
    if (detail::rule_excluded149(state, rule)) {
      query.excluded_rule_ids.push_back(rule.id);
      continue;
    }
    if (!rule.enabled) continue;
    double level = 0.0;
    bool supplied = false;
    for (const std::pair<std::string, double>& entry : levels)
      if (entry.first == rule.trigger_bus) {
        level = entry.second;
        supplied = true;
      }
    if (supplied && level >= rule.threshold_db) {
      query.active_rule_ids.push_back(rule.id);
      query.reduction_db =
          std::max(query.reduction_db, rule.reduction_db);
    }
  }
  query.known = true;
  query.status = "reduction_db=" +
                 detail::num149(query.reduction_db) +
                 ":active=" +
                 (query.active_rule_ids.empty()
                      ? std::string("none")
                      : detail::join149(
                            query.active_rule_ids)) +
                 ":excluded=" +
                 (query.excluded_rule_ids.empty()
                      ? std::string("none")
                      : detail::join149(
                            query.excluded_rule_ids));
  return query;
}

struct EffectiveGain149 {
  bool known = false;
  std::string status;
  bool audible = false;
  double gain_db = 0.0;     // ancestors summed
  double ducking_db = 0.0;  // per-node max, summed
                            // along the chain
  double net_db = 0.0;      // gain - ducking
};

// Effective gain of a bus under authored trigger
// levels: gain sums up to the master root, ducking
// applies per node along the chain (a descendant
// inherits ancestor ducking), audibility follows
// mute/solo. Missing bus or bad levels withhold.
inline EffectiveGain149 effective_gain149(
    const State149& state, const std::string& id,
    const LevelMap149& levels) {
  EffectiveGain149 out;
  const Bus149* bus = find_bus149(state, id);
  if (bus == nullptr) {
    out.status = detail::err149("BusUnknown", "id=" + id);
    return out;
  }
  out.audible = bus_audible149(state, id);
  const Bus149* cur = bus;
  while (cur != nullptr) {
    out.gain_db += cur->gain_db;
    const DuckingQuery149 duck =
        ducking_for_bus149(state, cur->id, levels);
    if (!duck.known) {
      out.status = duck.status;
      out.gain_db = 0.0;
      out.ducking_db = 0.0;
      out.net_db = 0.0;
      return out;
    }
    out.ducking_db += duck.reduction_db;
    if (cur->parent_id.empty()) break;
    cur = find_bus149(state, cur->parent_id);
    if (cur == nullptr) {
      out.status =
          detail::err149("BusParentDangling", "id=" + id);
      out.gain_db = 0.0;
      out.ducking_db = 0.0;
      out.net_db = 0.0;
      return out;
    }
  }
  out.net_db = out.gain_db - out.ducking_db;
  out.known = true;
  out.status = std::string(out.audible ? "audible"
                                       : "inaudible") +
               ":gain_db=" + detail::num149(out.gain_db) +
               ":ducking_db=" +
               detail::num149(out.ducking_db) +
               ":net_db=" + detail::num149(out.net_db);
  return out;
}

struct DuckingSim149 {
  bool known = false;
  std::string status;
  std::vector<double> reductions_db;  // one per step
  double peak_reduction_db = 0.0;
};

// Step one rule over authored trigger levels, dt_ms
// per step, with linear ramps: attack moves the
// reduction toward the full amount over attack_ms
// (0 = instant), hold keeps it after the trigger
// drops below threshold, then release ramps it back
// to zero over release_ms (0 = instant). A missing,
// orphan, self, cycle or disabled rule, an empty
// level list, a non-finite level or a non-positive
// dt withholds by name, never a faked envelope.
inline DuckingSim149 simulate_ducking149(
    const State149& state, const std::string& rule_id,
    const std::vector<double>& trigger_levels_db,
    double dt_ms) {
  DuckingSim149 sim;
  const Rule149* rule = find_rule149(state, rule_id);
  if (rule == nullptr) {
    sim.status =
        detail::err149("RuleUnknown", "id=" + rule_id);
    return sim;
  }
  if (detail::rule_orphan149(state, *rule)) {
    sim.status =
        detail::err149("OrphanRule", "rule=" + rule_id);
    return sim;
  }
  if (detail::rule_self149(*rule)) {
    sim.status =
        detail::err149("SelfDucking", "rule=" + rule_id);
    return sim;
  }
  if (detail::cycle_partner149(state, *rule) != nullptr) {
    sim.status =
        detail::err149("DuckingCycle", "rule=" + rule_id);
    return sim;
  }
  if (!rule->enabled) {
    sim.status =
        detail::err149("RuleDisabled", "rule=" + rule_id);
    return sim;
  }
  if (trigger_levels_db.empty()) {
    sim.status =
        detail::err149("SimLevelsEmpty", "rule=" + rule_id);
    return sim;
  }
  if (!std::isfinite(dt_ms) || dt_ms <= 0.0) {
    sim.status = detail::err149(
        "SimDtInvalid", "dt_ms=" + detail::num149(dt_ms));
    return sim;
  }
  for (std::size_t i = 0; i < trigger_levels_db.size(); ++i)
    if (!std::isfinite(trigger_levels_db[i])) {
      sim.status = detail::err149(
          "LevelNotFinite",
          "step=" + std::to_string(i));
      return sim;
    }
  double current = 0.0;
  double hold_left = 0.0;
  for (double level : trigger_levels_db) {
    if (level >= rule->threshold_db) {
      hold_left = rule->hold_ms;
      if (rule->attack_ms <= 0.0) {
        current = rule->reduction_db;
      } else {
        const double step =
            rule->reduction_db * dt_ms / rule->attack_ms;
        current =
            std::min(rule->reduction_db, current + step);
      }
    } else {
      double release_dt = dt_ms;
      if (hold_left > 0.0) {
        const double held = std::min(hold_left, dt_ms);
        hold_left -= held;
        release_dt = dt_ms - held;
      }
      if (release_dt > 0.0) {
        if (rule->release_ms <= 0.0) {
          current = 0.0;
        } else {
          const double step = rule->reduction_db *
                              release_dt / rule->release_ms;
          current = std::max(0.0, current - step);
        }
      }
    }
    sim.reductions_db.push_back(current);
    sim.peak_reduction_db =
        std::max(sim.peak_reduction_db, current);
  }
  sim.known = true;
  sim.status = "steps=" +
               std::to_string(sim.reductions_db.size()) +
               ":peak_reduction_db=" +
               detail::num149(sim.peak_reduction_db);
  return sim;
}

// ---- Meter maths (pure) ----------------------------
struct Db149 {
  bool known = false;
  std::string status;
  double value_db = kMeterFloorDb149;
};
inline Db149 linear_to_db149(double linear) {
  Db149 out;
  if (!std::isfinite(linear)) {
    out.status = detail::err149("LinearNotFinite", "meter");
    return out;
  }
  if (linear < 0.0) {
    out.status = detail::err149(
        "LinearNegative",
        "value=" + detail::num149(linear));
    return out;
  }
  out.known = true;
  out.value_db =
      linear <= 0.0
          ? kMeterFloorDb149
          : std::max(kMeterFloorDb149,
                     20.0 * std::log10(linear));
  out.status = linear <= 0.0 ? "silence_floor" : "ok";
  return out;
}
inline Db149 db_to_linear149(double db) {
  Db149 out;
  if (!std::isfinite(db)) {
    out.status = detail::err149("DbNotFinite", "meter");
    return out;
  }
  out.known = true;
  out.value_db = std::pow(10.0, db / 20.0);
  out.status = "ok";
  return out;
}

struct Meter149 {
  bool known = false;
  std::string status;
  std::size_t sample_count = 0;
  double peak_linear = 0.0;
  double peak_db = kMeterFloorDb149;
  double rms_linear = 0.0;
  double rms_db = kMeterFloorDb149;
  double crest_db = 0.0;  // peak_db - rms_db
  double dc_offset = 0.0;
  std::size_t clipped_count = 0;  // |sample| >= 1
  bool silent = false;
};

// Peak / RMS / crest / DC over one sample block.
// Empty input or a non-finite sample withholds by
// name; silence reports the -120 dB floor with
// silent=true, never a faked -inf.
inline Meter149 meter149(const std::vector<double>& samples) {
  Meter149 out;
  if (samples.empty()) {
    out.status = detail::err149("MeterEmpty", "samples=0");
    return out;
  }
  double peak = 0.0;
  double sum = 0.0;
  double sum_sq = 0.0;
  for (std::size_t i = 0; i < samples.size(); ++i) {
    const double sample = samples[i];
    if (!std::isfinite(sample)) {
      out.status = detail::err149(
          "MeterSampleNotFinite",
          "index=" + std::to_string(i));
      return out;
    }
    peak = std::max(peak, std::fabs(sample));
    sum += sample;
    sum_sq += sample * sample;
    if (std::fabs(sample) >= 1.0) ++out.clipped_count;
  }
  const double count = static_cast<double>(samples.size());
  out.sample_count = samples.size();
  out.peak_linear = peak;
  out.rms_linear = std::sqrt(sum_sq / count);
  out.dc_offset = sum / count;
  out.silent = peak <= 0.0;
  out.peak_db = linear_to_db149(peak).value_db;
  out.rms_db = linear_to_db149(out.rms_linear).value_db;
  out.crest_db = out.silent ? 0.0 : out.peak_db - out.rms_db;
  out.known = true;
  out.status = out.silent ? "silence_floor" : "ok";
  return out;
}

struct Fraction149 {
  bool known = false;
  std::string status;
  double value = 0.0;  // 0..1 bar fraction
};
// Bar fraction for a level between floor and ceil
// dB, clamped and disclosed; an inverted or
// non-finite range withholds by name.
inline Fraction149 meter_fraction149(double level_db,
                                     double floor_db,
                                     double ceil_db) {
  Fraction149 out;
  if (!std::isfinite(level_db) || !std::isfinite(floor_db) ||
      !std::isfinite(ceil_db) || ceil_db <= floor_db) {
    out.status = detail::err149(
        "MeterRangeInvalid",
        "floor=" + detail::num149(floor_db) +
            ":ceil=" + detail::num149(ceil_db));
    return out;
  }
  const double raw =
      (level_db - floor_db) / (ceil_db - floor_db);
  out.value = std::clamp(raw, 0.0, 1.0);
  out.known = true;
  out.status = raw < 0.0   ? "clamped_floor"
               : raw > 1.0 ? "clamped_ceil"
                           : "ok";
  return out;
}

// Peak-hold ballistics: the held peak decays toward
// the current level at decay_db_per_sec and never
// drops below it in one step.
inline Db149 peak_decay149(double previous_peak_db,
                           double current_db, double dt_ms,
                           double decay_db_per_sec) {
  Db149 out;
  if (!std::isfinite(previous_peak_db) ||
      !std::isfinite(current_db) || !std::isfinite(dt_ms) ||
      !std::isfinite(decay_db_per_sec) || dt_ms < 0.0 ||
      decay_db_per_sec < 0.0) {
    out.status = detail::err149("PeakDecayInvalid", "meter");
    return out;
  }
  const double decayed = previous_peak_db -
                         decay_db_per_sec * dt_ms / 1000.0;
  out.known = true;
  out.value_db = std::max(current_db, decayed);
  out.status = "ok";
  return out;
}

struct Samples149 {
  bool known = false;
  std::string status;
  std::vector<double> samples;
};
// Deterministic sine preview source for meter
// readouts; authored maths, not device audio.
inline Samples149 synth_sine149(double amplitude_db,
                                double frequency_hz,
                                double sample_rate_hz,
                                std::size_t count) {
  Samples149 out;
  if (!std::isfinite(amplitude_db) ||
      amplitude_db < kMinGainDb149 ||
      amplitude_db > kMaxGainDb149) {
    out.status = detail::err149(
        "SynthAmplitudeOutOfRange",
        "value=" + detail::num149(amplitude_db));
    return out;
  }
  if (!std::isfinite(frequency_hz) ||
      !std::isfinite(sample_rate_hz) || frequency_hz <= 0.0 ||
      sample_rate_hz <= 0.0 ||
      frequency_hz >= sample_rate_hz / 2.0) {
    out.status = detail::err149(
        "SynthFrequencyInvalid",
        "frequency=" + detail::num149(frequency_hz) +
            ":sample_rate=" +
            detail::num149(sample_rate_hz));
    return out;
  }
  if (count == 0 || count > kMaxSynthSamples149) {
    out.status = detail::err149(
        "SynthCountInvalid",
        "count=" + std::to_string(count));
    return out;
  }
  const double amplitude =
      db_to_linear149(amplitude_db).value_db;
  const double two_pi = 6.283185307179586;
  out.samples.reserve(count);
  for (std::size_t i = 0; i < count; ++i)
    out.samples.push_back(
        amplitude *
        std::sin(two_pi * frequency_hz *
                 static_cast<double>(i) / sample_rate_hz));
  out.known = true;
  out.status = "ok";
  return out;
}

// ---- Rows / summary --------------------------------
struct BusRow149 {
  std::string id;
  std::string kind;
  std::string parent_id;
  int depth = -1;
  double gain_db = 0.0;
  double effective_gain_db = 0.0;  // ancestors summed
  double ducking_db = 0.0;         // at preview levels
  double net_db = 0.0;
  double preview_level_db = 0.0;
  bool muted = false;
  bool solo = false;
  bool audible = false;
  std::string status;
};
struct RuleRow149 {
  std::string id;
  std::string trigger_bus;
  std::string target_bus;
  double threshold_db = 0.0;
  double reduction_db = 0.0;
  double attack_ms = 0.0;
  double hold_ms = 0.0;
  double release_ms = 0.0;
  bool enabled = true;
  bool orphan = false;
  bool self_ducking = false;
  bool in_cycle = false;
  bool active_at_preview = false;
  std::string status;
};
struct Summary149 {
  std::size_t bus_count = 0;
  std::size_t rule_count = 0;
  std::size_t audible_count = 0;
  std::size_t muted_count = 0;
  std::size_t solo_count = 0;
  std::size_t active_rule_count = 0;
  std::size_t excluded_rule_count = 0;
  std::size_t inactive_rule_count = 0;
  std::size_t diagnostic_count = 0;
  std::string status;
};

namespace detail {
inline std::string bus_status149(
    const State149& state, const Bus149& bus,
    const std::vector<Diagnostic149>& diagnostics) {
  std::vector<std::string> names;
  for (const Diagnostic149& diagnostic : diagnostics)
    if (diagnostic.bus_id == bus.id)
      names.push_back(
          diagnostic_kind_name149(diagnostic.kind));
  (void)state;
  return names.empty() ? "ok" : join149(names);
}
inline std::string rule_status149(
    const Rule149& rule,
    const std::vector<Diagnostic149>& diagnostics) {
  std::vector<std::string> names;
  for (const Diagnostic149& diagnostic : diagnostics)
    if (diagnostic.rule_id == rule.id ||
        diagnostic.other_rule_id == rule.id)
      names.push_back(
          diagnostic_kind_name149(diagnostic.kind));
  if (!names.empty()) return join149(names);
  return rule.enabled ? "ok" : "disabled";
}
}  // namespace detail

inline std::vector<BusRow149> bus_rows149(
    const State149& state) {
  const std::vector<Diagnostic149> diagnostics =
      diagnostics149(state);
  const LevelMap149 levels = preview_levels149(state);
  std::vector<BusRow149> rows;
  for (const Bus149& bus : state.buses) {
    BusRow149 row;
    row.id = bus.id;
    row.kind = bus_kind_name149(bus.kind);
    row.parent_id = bus.parent_id;
    row.depth = bus_depth149(state, bus.id);
    row.gain_db = bus.gain_db;
    const EffectiveGain149 effective =
        effective_gain149(state, bus.id, levels);
    row.effective_gain_db = effective.gain_db;
    row.ducking_db = effective.ducking_db;
    row.net_db = effective.net_db;
    row.preview_level_db = bus.preview_level_db;
    row.muted = bus.muted;
    row.solo = bus.solo;
    row.audible = bus_audible149(state, bus.id);
    row.status = detail::bus_status149(state, bus, diagnostics);
    rows.push_back(row);
  }
  return rows;
}
inline std::vector<RuleRow149> rule_rows149(
    const State149& state) {
  const std::vector<Diagnostic149> diagnostics =
      diagnostics149(state);
  std::vector<RuleRow149> rows;
  for (const Rule149& rule : state.rules) {
    RuleRow149 row;
    row.id = rule.id;
    row.trigger_bus = rule.trigger_bus;
    row.target_bus = rule.target_bus;
    row.threshold_db = rule.threshold_db;
    row.reduction_db = rule.reduction_db;
    row.attack_ms = rule.attack_ms;
    row.hold_ms = rule.hold_ms;
    row.release_ms = rule.release_ms;
    row.enabled = rule.enabled;
    row.orphan = detail::rule_orphan149(state, rule);
    row.self_ducking = detail::rule_self149(rule);
    row.in_cycle =
        detail::cycle_partner149(state, rule) != nullptr;
    const Bus149* trigger = find_bus149(state, rule.trigger_bus);
    row.active_at_preview =
        rule.enabled && !row.orphan && !row.self_ducking &&
        !row.in_cycle && trigger != nullptr &&
        trigger->preview_level_db >= rule.threshold_db;
    row.status = detail::rule_status149(rule, diagnostics);
    rows.push_back(row);
  }
  return rows;
}
inline Summary149 summary149(const State149& state) {
  Summary149 summary;
  summary.bus_count = state.buses.size();
  summary.rule_count = state.rules.size();
  for (const Bus149& bus : state.buses) {
    if (bus_audible149(state, bus.id))
      ++summary.audible_count;
    if (bus.muted) ++summary.muted_count;
    if (bus.solo) ++summary.solo_count;
  }
  for (const RuleRow149& row : rule_rows149(state)) {
    if (row.active_at_preview)
      ++summary.active_rule_count;
    else if (row.orphan || row.self_ducking || row.in_cycle)
      ++summary.excluded_rule_count;
    else
      ++summary.inactive_rule_count;
  }
  summary.diagnostic_count = diagnostic_count149(state);
  summary.status =
      summary.diagnostic_count == 0
          ? "ok"
          : std::to_string(summary.diagnostic_count) +
                " diagnostics";
  return summary;
}

// ---- Authored demo ---------------------------------
// Disclosed authored example (nothing is played or
// metered): 7 buses, 7 rules, exactly 4 diagnostics
// (ui gain +18 dB out of range, ambience<->sfx
// ducking cycle, ambience self-ducking, one orphan
// rule from a removed legacy bus). At preview
// levels voice (-12 dB) ducks music by 12 dB and
// ambience by 8 dB; sfx (-14 dB) stays under its
// -10 dB threshold on music.
inline State149 make_demo_state149() {
  State149 state;
  const auto bus = [&state](const char* id, BusKind149 kind,
                            const char* parent, double gain,
                            bool muted, double preview) {
    Bus149 entry;
    entry.id = id;
    entry.kind = kind;
    entry.parent_id = parent;
    entry.gain_db = gain;
    entry.muted = muted;
    entry.solo = false;
    entry.preview_level_db = preview;
    state.buses.push_back(entry);
  };
  bus("master", BusKind149::Master, "", 0.0, false, -9.0);
  bus("music", BusKind149::Music, "master", -6.0, false,
      -18.0);
  bus("music_combat", BusKind149::Music, "music", -4.0,
      false, -15.0);
  bus("sfx", BusKind149::Sfx, "master", -3.0, false, -14.0);
  bus("voice", BusKind149::Voice, "master", 0.0, false,
      -12.0);
  bus("ambience", BusKind149::Ambience, "master", -12.0,
      false, -30.0);
  bus("ui", BusKind149::Ui, "master", 18.0, true, -20.0);
  const auto rule = [&state](const char* id,
                             const char* trigger,
                             const char* target,
                             double threshold,
                             double reduction, double attack,
                             double hold, double release) {
    Rule149 entry;
    entry.id = id;
    entry.trigger_bus = trigger;
    entry.target_bus = target;
    entry.threshold_db = threshold;
    entry.reduction_db = reduction;
    entry.attack_ms = attack;
    entry.hold_ms = hold;
    entry.release_ms = release;
    entry.enabled = true;
    state.rules.push_back(entry);
  };
  rule("duck_voice_music", "voice", "music", -20.0, 12.0,
       50.0, 100.0, 400.0);
  rule("duck_voice_ambience", "voice", "ambience", -24.0,
       8.0, 80.0, 0.0, 600.0);
  rule("duck_sfx_music", "sfx", "music", -10.0, 6.0, 20.0,
       0.0, 250.0);
  rule("duck_ambience_sfx", "ambience", "sfx", -36.0, 5.0,
       120.0, 0.0, 500.0);
  rule("duck_sfx_ambience", "sfx", "ambience", -20.0, 5.0,
       120.0, 0.0, 500.0);
  rule("duck_self_ambience", "ambience", "ambience", -30.0,
       4.0, 60.0, 0.0, 300.0);
  rule("duck_orphan_legacy", "legacy_bus", "music", -18.0,
       10.0, 40.0, 50.0, 350.0);
  return state;
}

// ---- Serialization ---------------------------------
inline std::string serialize149(const State149& state) {
  std::string out = "weftforge-mixer149 1\n";
  out += "settings master_bus=";
  out += kMasterBus149;
  out += state.authored_only ? " authored_only=1\n"
                              : " authored_only=0\n";
  out += "buses count=" + std::to_string(state.buses.size()) +
         "\n";
  for (const Bus149& bus : state.buses) {
    out += "bus id=" + bus.id;
    out += " kind=";
    out += bus_kind_name149(bus.kind);
    out += " parent=" +
           (bus.parent_id.empty() ? std::string("-")
                                  : bus.parent_id);
    out += " gain=" + detail::num_exact149(bus.gain_db);
    out += bus.muted ? " muted=1" : " muted=0";
    out += bus.solo ? " solo=1" : " solo=0";
    out += " preview=" +
           detail::num_exact149(bus.preview_level_db);
    out += "\n";
  }
  out += "rules count=" + std::to_string(state.rules.size()) +
         "\n";
  for (const Rule149& rule : state.rules) {
    out += "rule id=" + rule.id;
    out += " trigger=" + rule.trigger_bus;
    out += " target=" + rule.target_bus;
    out += " threshold=" +
           detail::num_exact149(rule.threshold_db);
    out += " reduction=" +
           detail::num_exact149(rule.reduction_db);
    out += " attack=" + detail::num_exact149(rule.attack_ms);
    out += " hold=" + detail::num_exact149(rule.hold_ms);
    out += " release=" +
           detail::num_exact149(rule.release_ms);
    out += rule.enabled ? " enabled=1\n" : " enabled=0\n";
  }
  out += "end\n";
  return out;
}

namespace detail {
inline std::vector<std::string> split_lines149(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t begin = 0;
  while (begin < text.size()) {
    const std::size_t nl = text.find('\n', begin);
    if (nl == std::string::npos) {
      lines.push_back(text.substr(begin));
      break;
    }
    lines.push_back(text.substr(begin, nl - begin));
    begin = nl + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields149(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t begin = 0;
  while (begin < line.size()) {
    const std::size_t sp = line.find(' ', begin);
    if (sp == std::string::npos) {
      fields.push_back(line.substr(begin));
      break;
    }
    fields.push_back(line.substr(begin, sp - begin));
    begin = sp + 1;
  }
  return fields;
}
inline bool field149(const std::vector<std::string>& fields,
                     std::size_t at, const char* key,
                     std::string* value) {
  if (at >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[at].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[at].substr(prefix.size());
  return !value->empty();
}
inline bool parse_count149(const std::string& text,
                           std::size_t* value) {
  if (text.empty() || text.size() > 10) return false;
  std::size_t parsed = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    parsed = parsed * 10 + static_cast<std::size_t>(c - '0');
  }
  *value = parsed;
  return true;
}
inline bool parse_number149(const std::string& text,
                            double* value) {
  if (text.empty()) return false;
  char* end = nullptr;
  const double parsed = std::strtod(text.c_str(), &end);
  if (end == text.c_str() || *end != '\0') return false;
  if (!std::isfinite(parsed)) return false;
  *value = parsed;
  return true;
}
inline bool parse_flag149(const std::string& text,
                          bool* value) {
  if (text == "0") {
    *value = false;
    return true;
  }
  if (text == "1") {
    *value = true;
    return true;
  }
  return false;
}
inline std::string malformed149(const std::string& where) {
  return err149("MalformedText", where);
}
}  // namespace detail

// Strict parser: exact header, exact field order,
// counts must match the lines that follow, numbers
// finite, no trailing lines, authored_only must be
// 1, and the whole candidate must validate
// structurally. Diagnostics round-trip: an orphan
// rule and an out-of-range gain are named
// diagnostics, not parse failures. Any malformation
// is refused by name and the target state is left
// byte-identical.
inline std::string deserialize149(const std::string& text,
                                  State149* state) {
  if (state == nullptr)
    return detail::err149("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines149(text);
  std::size_t at = 0;
  const auto next_fields = [&]() {
    std::vector<std::string> fields;
    if (at < lines.size())
      fields = detail::split_fields149(lines[at]);
    ++at;
    return fields;
  };
  if (lines.empty() || lines[0] != "weftforge-mixer149 1")
    return detail::malformed149("header");
  at = 1;
  State149 candidate;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  candidate.query_target = state->query_target;
  candidate.query_trigger_level_db =
      state->query_trigger_level_db;
  {
    const std::vector<std::string> fields = next_fields();
    std::string master;
    std::string authored;
    if (fields.size() != 3 || fields[0] != "settings" ||
        !detail::field149(fields, 1, "master_bus", &master) ||
        !detail::field149(fields, 2, "authored_only",
                          &authored))
      return detail::malformed149("settings_line");
    if (master != kMasterBus149)
      return detail::err149("MasterBusMismatch",
                            "master_bus=" + master);
    bool flag = false;
    if (!detail::parse_flag149(authored, &flag))
      return detail::malformed149("settings_line");
    candidate.authored_only = flag;
  }
  std::size_t bus_count = 0;
  {
    const std::vector<std::string> fields = next_fields();
    std::string count;
    if (fields.size() != 2 || fields[0] != "buses" ||
        !detail::field149(fields, 1, "count", &count) ||
        !detail::parse_count149(count, &bus_count))
      return detail::malformed149("buses_line");
  }
  for (std::size_t i = 0; i < bus_count; ++i) {
    const std::vector<std::string> fields = next_fields();
    Bus149 bus;
    std::string kind;
    std::string parent;
    std::string gain;
    std::string muted;
    std::string solo;
    std::string preview;
    if (fields.size() != 8 || fields[0] != "bus" ||
        !detail::field149(fields, 1, "id", &bus.id) ||
        !detail::field149(fields, 2, "kind", &kind) ||
        !detail::field149(fields, 3, "parent", &parent) ||
        !detail::field149(fields, 4, "gain", &gain) ||
        !detail::field149(fields, 5, "muted", &muted) ||
        !detail::field149(fields, 6, "solo", &solo) ||
        !detail::field149(fields, 7, "preview", &preview) ||
        !detail::parse_number149(gain, &bus.gain_db) ||
        !detail::parse_flag149(muted, &bus.muted) ||
        !detail::parse_flag149(solo, &bus.solo) ||
        !detail::parse_number149(preview,
                                 &bus.preview_level_db))
      return detail::malformed149("bus_line");
    if (!bus_kind_from_name149(kind, &bus.kind))
      return detail::err149("BusKindUnknown",
                            "kind=" + kind);
    bus.parent_id = parent == "-" ? "" : parent;
    candidate.buses.push_back(bus);
  }
  std::size_t rule_count = 0;
  {
    const std::vector<std::string> fields = next_fields();
    std::string count;
    if (fields.size() != 2 || fields[0] != "rules" ||
        !detail::field149(fields, 1, "count", &count) ||
        !detail::parse_count149(count, &rule_count))
      return detail::malformed149("rules_line");
  }
  for (std::size_t i = 0; i < rule_count; ++i) {
    const std::vector<std::string> fields = next_fields();
    Rule149 rule;
    std::string threshold;
    std::string reduction;
    std::string attack;
    std::string hold;
    std::string release;
    std::string enabled;
    if (fields.size() != 10 || fields[0] != "rule" ||
        !detail::field149(fields, 1, "id", &rule.id) ||
        !detail::field149(fields, 2, "trigger",
                          &rule.trigger_bus) ||
        !detail::field149(fields, 3, "target",
                          &rule.target_bus) ||
        !detail::field149(fields, 4, "threshold",
                          &threshold) ||
        !detail::field149(fields, 5, "reduction",
                          &reduction) ||
        !detail::field149(fields, 6, "attack", &attack) ||
        !detail::field149(fields, 7, "hold", &hold) ||
        !detail::field149(fields, 8, "release", &release) ||
        !detail::field149(fields, 9, "enabled", &enabled) ||
        !detail::parse_number149(threshold,
                                 &rule.threshold_db) ||
        !detail::parse_number149(reduction,
                                 &rule.reduction_db) ||
        !detail::parse_number149(attack, &rule.attack_ms) ||
        !detail::parse_number149(hold, &rule.hold_ms) ||
        !detail::parse_number149(release,
                                 &rule.release_ms) ||
        !detail::parse_flag149(enabled, &rule.enabled))
      return detail::malformed149("rule_line");
    candidate.rules.push_back(rule);
  }
  {
    const std::vector<std::string> fields = next_fields();
    if (fields.size() != 1 || fields[0] != "end")
      return detail::malformed149("end_line");
  }
  if (at != lines.size())
    return detail::malformed149("trailing");
  const std::string error = validate_state149(candidate);
  if (!error.empty()) return error;
  *state = candidate;
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string commit149(State149* state,
                             State149 candidate) {
  const std::string error = validate_state149(candidate);
  if (!error.empty()) return error;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  candidate.query_target = state->query_target;
  candidate.query_trigger_level_db =
      state->query_trigger_level_db;
  *state = std::move(candidate);
  return "";
}
inline Bus149* mutable_bus149(State149* state,
                              const std::string& id) {
  for (Bus149& bus : state->buses)
    if (bus.id == id) return &bus;
  return nullptr;
}
inline Rule149* mutable_rule149(State149* state,
                                const std::string& id) {
  for (Rule149& rule : state->rules)
    if (rule.id == id) return &rule;
  return nullptr;
}
// Refuse an edit that would leave the edited rule
// self-ducking, orphaned or in a cycle; healing a
// pre-existing diagnostic is never blocked because
// only the edited rule is judged.
inline std::string rule_edit_guard149(
    const State149& candidate, const std::string& rule_id) {
  const Rule149* rule = find_rule149(candidate, rule_id);
  if (rule == nullptr)
    return err149("RuleUnknown", "id=" + rule_id);
  if (rule_orphan149(candidate, *rule))
    return err149("OrphanRule",
                  "rule=" + rule_id + ":trigger=" +
                      rule->trigger_bus + ":target=" +
                      rule->target_bus);
  if (rule_self149(*rule))
    return err149("SelfDucking",
                  "rule=" + rule_id + ":bus=" +
                      rule->trigger_bus);
  const Rule149* partner =
      cycle_partner149(candidate, *rule);
  if (partner != nullptr)
    return err149("DuckingCycle",
                  "rules=" + rule_id + "," + partner->id +
                      ":buses=" + rule->trigger_bus + "<->" +
                      rule->target_bus);
  return "";
}
inline std::string bus_edit_guard149(const Bus149& bus) {
  if (!gain_legal149(bus.gain_db))
    return err149("GainOutOfRange",
                  "bus=" + bus.id + ":gain_db=" +
                      num149(bus.gain_db) + ":range=" +
                      num149(kMinGainDb149) + ".." +
                      num149(kMaxGainDb149));
  if (bus.muted && bus.solo)
    return err149("MutedSolo", "bus=" + bus.id);
  return "";
}
}  // namespace detail

inline std::string add_bus149(State149* state,
                              const Bus149& bus) {
  if (state == nullptr)
    return detail::err149("NullTarget", "add_bus");
  const std::string guard = detail::bus_edit_guard149(bus);
  if (!guard.empty()) return guard;
  State149 candidate = *state;
  candidate.buses.push_back(bus);
  return detail::commit149(state, std::move(candidate));
}
inline std::string remove_bus149(State149* state,
                                 const std::string& id) {
  if (state == nullptr)
    return detail::err149("NullTarget", "remove_bus");
  const Bus149* bus = find_bus149(*state, id);
  if (bus == nullptr)
    return detail::err149("BusUnknown", "id=" + id);
  if (bus->parent_id.empty())
    return detail::err149("MasterRemovalRefused", "id=" + id);
  for (const Bus149& entry : state->buses)
    if (entry.parent_id == id)
      return detail::err149("BusInUse",
                            "id=" + id + ":child=" + entry.id);
  // Rules referencing the removed bus stay as orphan
  // rows in the same transaction, kept and named.
  State149 candidate = *state;
  std::vector<Bus149> kept;
  for (const Bus149& entry : candidate.buses)
    if (entry.id != id) kept.push_back(entry);
  candidate.buses = kept;
  return detail::commit149(state, std::move(candidate));
}
inline std::string rename_bus149(State149* state,
                                 const std::string& id,
                                 const std::string& new_id) {
  if (state == nullptr)
    return detail::err149("NullTarget", "rename_bus");
  const Bus149* bus = find_bus149(*state, id);
  if (bus == nullptr)
    return detail::err149("BusUnknown", "id=" + id);
  if (bus->parent_id.empty())
    return detail::err149("MasterRenameRefused", "id=" + id);
  if (!detail::id_ok149(new_id))
    return detail::err149("BusIdInvalid", "id=" + new_id);
  if (find_bus149(*state, new_id) != nullptr)
    return detail::err149("DuplicateBus", "id=" + new_id);
  for (const Rule149& rule : state->rules)
    if ((rule.trigger_bus == new_id ||
         rule.target_bus == new_id) &&
        detail::rule_orphan149(*state, rule))
      return detail::err149("OrphanAdoptionRefused",
                            "bus=" + new_id +
                                ":rule=" + rule.id);
  State149 candidate = *state;
  detail::mutable_bus149(&candidate, id)->id = new_id;
  for (Bus149& entry : candidate.buses)
    if (entry.parent_id == id) entry.parent_id = new_id;
  for (Rule149& rule : candidate.rules) {
    if (rule.trigger_bus == id) rule.trigger_bus = new_id;
    if (rule.target_bus == id) rule.target_bus = new_id;
  }
  return detail::commit149(state, std::move(candidate));
}
inline std::string set_bus_parent149(
    State149* state, const std::string& id,
    const std::string& parent_id) {
  if (state == nullptr)
    return detail::err149("NullTarget", "set_bus_parent");
  const Bus149* bus = find_bus149(*state, id);
  if (bus == nullptr)
    return detail::err149("BusUnknown", "id=" + id);
  if (bus->parent_id.empty())
    return detail::err149("MasterReparentRefused",
                          "id=" + id);
  if (parent_id.empty())
    return detail::err149("RootCountInvalid",
                          "id=" + id + ":parent=-");
  if (find_bus149(*state, parent_id) == nullptr)
    return detail::err149("BusParentDangling",
                          "id=" + id + ":parent=" + parent_id);
  State149 candidate = *state;
  detail::mutable_bus149(&candidate, id)->parent_id =
      parent_id;
  return detail::commit149(state, std::move(candidate));
}
inline std::string set_bus_kind149(State149* state,
                                   const std::string& id,
                                   BusKind149 kind) {
  if (state == nullptr)
    return detail::err149("NullTarget", "set_bus_kind");
  if (find_bus149(*state, id) == nullptr)
    return detail::err149("BusUnknown", "id=" + id);
  State149 candidate = *state;
  detail::mutable_bus149(&candidate, id)->kind = kind;
  return detail::commit149(state, std::move(candidate));
}
inline std::string set_bus_gain149(State149* state,
                                   const std::string& id,
                                   double gain_db) {
  if (state == nullptr)
    return detail::err149("NullTarget", "set_bus_gain");
  if (find_bus149(*state, id) == nullptr)
    return detail::err149("BusUnknown", "id=" + id);
  // Only the gain diagnostic guards this edit, so
  // healing an out-of-range gain is never blocked by
  // a standing muted+solo diagnostic on the bus.
  if (!gain_legal149(gain_db))
    return detail::err149(
        "GainOutOfRange",
        "bus=" + id + ":gain_db=" + detail::num149(gain_db) +
            ":range=" + detail::num149(kMinGainDb149) + ".." +
            detail::num149(kMaxGainDb149));
  State149 candidate = *state;
  detail::mutable_bus149(&candidate, id)->gain_db = gain_db;
  return detail::commit149(state, std::move(candidate));
}
inline std::string set_bus_muted149(State149* state,
                                    const std::string& id,
                                    bool muted) {
  if (state == nullptr)
    return detail::err149("NullTarget", "set_bus_muted");
  if (find_bus149(*state, id) == nullptr)
    return detail::err149("BusUnknown", "id=" + id);
  Bus149 probe = *find_bus149(*state, id);
  probe.muted = muted;
  // Healing an out-of-range gain is set_bus_gain's
  // job; muting must not be blocked by it, so only
  // the muted+solo diagnostic guards this edit.
  if (probe.muted && probe.solo)
    return detail::err149("MutedSolo", "bus=" + id);
  State149 candidate = *state;
  detail::mutable_bus149(&candidate, id)->muted = muted;
  return detail::commit149(state, std::move(candidate));
}
inline std::string set_bus_solo149(State149* state,
                                   const std::string& id,
                                   bool solo) {
  if (state == nullptr)
    return detail::err149("NullTarget", "set_bus_solo");
  if (find_bus149(*state, id) == nullptr)
    return detail::err149("BusUnknown", "id=" + id);
  Bus149 probe = *find_bus149(*state, id);
  probe.solo = solo;
  if (probe.muted && probe.solo)
    return detail::err149("MutedSolo", "bus=" + id);
  State149 candidate = *state;
  detail::mutable_bus149(&candidate, id)->solo = solo;
  return detail::commit149(state, std::move(candidate));
}
inline std::string set_bus_preview149(State149* state,
                                      const std::string& id,
                                      double preview_level_db) {
  if (state == nullptr)
    return detail::err149("NullTarget", "set_bus_preview");
  if (find_bus149(*state, id) == nullptr)
    return detail::err149("BusUnknown", "id=" + id);
  State149 candidate = *state;
  detail::mutable_bus149(&candidate, id)->preview_level_db =
      preview_level_db;
  return detail::commit149(state, std::move(candidate));
}

inline std::string add_rule149(State149* state,
                               const Rule149& rule) {
  if (state == nullptr)
    return detail::err149("NullTarget", "add_rule");
  State149 candidate = *state;
  candidate.rules.push_back(rule);
  const std::string structural =
      validate_state149(candidate);
  if (!structural.empty()) return structural;
  const std::string guard =
      detail::rule_edit_guard149(candidate, rule.id);
  if (!guard.empty()) return guard;
  return detail::commit149(state, std::move(candidate));
}
inline std::string remove_rule149(State149* state,
                                  const std::string& id) {
  if (state == nullptr)
    return detail::err149("NullTarget", "remove_rule");
  if (find_rule149(*state, id) == nullptr)
    return detail::err149("RuleUnknown", "id=" + id);
  State149 candidate = *state;
  std::vector<Rule149> kept;
  for (const Rule149& entry : candidate.rules)
    if (entry.id != id) kept.push_back(entry);
  candidate.rules = kept;
  return detail::commit149(state, std::move(candidate));
}
namespace detail {
inline std::string edit_rule149(State149* state,
                                const std::string& id,
                                const Rule149& edited) {
  const Rule149* before = find_rule149(*state, id);
  if (before == nullptr)
    return err149("RuleUnknown", "id=" + id);
  const bool was_orphan = rule_orphan149(*state, *before);
  const bool was_self = rule_self149(*before);
  const bool was_cycle =
      cycle_partner149(*state, *before) != nullptr;
  State149 candidate = *state;
  *mutable_rule149(&candidate, id) = edited;
  const std::string structural =
      validate_state149(candidate);
  if (!structural.empty()) return structural;
  // Refuse only a diagnostic this edit creates; a
  // standing orphan / self / cycle diagnostic on the
  // edited rule does not block parameter heals.
  const Rule149* after = find_rule149(candidate, id);
  if (!was_orphan && rule_orphan149(candidate, *after))
    return err149("OrphanRule",
                  "rule=" + id + ":trigger=" +
                      after->trigger_bus + ":target=" +
                      after->target_bus);
  if (!was_self && rule_self149(*after))
    return err149("SelfDucking",
                  "rule=" + id + ":bus=" + after->trigger_bus);
  const Rule149* partner = cycle_partner149(candidate, *after);
  if (!was_cycle && partner != nullptr)
    return err149("DuckingCycle",
                  "rules=" + id + "," + partner->id +
                      ":buses=" + after->trigger_bus + "<->" +
                      after->target_bus);
  return commit149(state, std::move(candidate));
}
}  // namespace detail
inline std::string set_rule_trigger149(
    State149* state, const std::string& id,
    const std::string& trigger_bus) {
  if (state == nullptr)
    return detail::err149("NullTarget", "set_rule_trigger");
  const Rule149* rule = find_rule149(*state, id);
  if (rule == nullptr)
    return detail::err149("RuleUnknown", "id=" + id);
  Rule149 edited = *rule;
  edited.trigger_bus = trigger_bus;
  return detail::edit_rule149(state, id, edited);
}
inline std::string set_rule_target149(
    State149* state, const std::string& id,
    const std::string& target_bus) {
  if (state == nullptr)
    return detail::err149("NullTarget", "set_rule_target");
  const Rule149* rule = find_rule149(*state, id);
  if (rule == nullptr)
    return detail::err149("RuleUnknown", "id=" + id);
  Rule149 edited = *rule;
  edited.target_bus = target_bus;
  return detail::edit_rule149(state, id, edited);
}
inline std::string set_rule_threshold149(State149* state,
                                         const std::string& id,
                                         double threshold_db) {
  if (state == nullptr)
    return detail::err149("NullTarget", "set_rule_threshold");
  const Rule149* rule = find_rule149(*state, id);
  if (rule == nullptr)
    return detail::err149("RuleUnknown", "id=" + id);
  Rule149 edited = *rule;
  edited.threshold_db = threshold_db;
  return detail::edit_rule149(state, id, edited);
}
inline std::string set_rule_reduction149(State149* state,
                                         const std::string& id,
                                         double reduction_db) {
  if (state == nullptr)
    return detail::err149("NullTarget", "set_rule_reduction");
  const Rule149* rule = find_rule149(*state, id);
  if (rule == nullptr)
    return detail::err149("RuleUnknown", "id=" + id);
  Rule149 edited = *rule;
  edited.reduction_db = reduction_db;
  return detail::edit_rule149(state, id, edited);
}
inline std::string set_rule_envelope149(State149* state,
                                        const std::string& id,
                                        double attack_ms,
                                        double hold_ms,
                                        double release_ms) {
  if (state == nullptr)
    return detail::err149("NullTarget", "set_rule_envelope");
  const Rule149* rule = find_rule149(*state, id);
  if (rule == nullptr)
    return detail::err149("RuleUnknown", "id=" + id);
  Rule149 edited = *rule;
  edited.attack_ms = attack_ms;
  edited.hold_ms = hold_ms;
  edited.release_ms = release_ms;
  return detail::edit_rule149(state, id, edited);
}
inline std::string set_rule_enabled149(State149* state,
                                       const std::string& id,
                                       bool enabled) {
  if (state == nullptr)
    return detail::err149("NullTarget", "set_rule_enabled");
  const Rule149* rule = find_rule149(*state, id);
  if (rule == nullptr)
    return detail::err149("RuleUnknown", "id=" + id);
  Rule149 edited = *rule;
  edited.enabled = enabled;
  // Disabling always heals or stands; enabling must
  // not create a self / cycle / orphan diagnostic.
  if (!enabled) {
    State149 candidate = *state;
    *detail::mutable_rule149(&candidate, id) = edited;
    return detail::commit149(state, std::move(candidate));
  }
  return detail::edit_rule149(state, id, edited);
}
inline std::string load_demo149(State149* state) {
  if (state == nullptr)
    return detail::err149("NullTarget", "load_demo");
  return detail::commit149(state, make_demo_state149());
}
inline std::string clear149(State149* state) {
  if (state == nullptr)
    return detail::err149("NullTarget", "clear");
  return detail::commit149(state, make_default_state149());
}

inline std::string claim_real_audio_output149() {
  return detail::err149("RealAudioOutputNotDone",
                        "mixer149");
}
inline std::string claim_listening149() {
  return detail::err149("ListeningNotDone", "mixer149");
}
inline std::string claim_persistence149() {
  return detail::err149("PersistenceNotDone", "mixer149");
}
inline std::string claim_real_gpu149() {
  return detail::err149("RealGpuNotVerified", "mixer149");
}

inline std::string describe149(const State149& state) {
  const Summary149 summary = summary149(state);
  std::string out = "mixer149 buses=";
  out += std::to_string(summary.bus_count);
  out += " rules=" + std::to_string(summary.rule_count);
  out += " audible=" + std::to_string(summary.audible_count);
  out += " muted=" + std::to_string(summary.muted_count);
  out += " solo=" + std::to_string(summary.solo_count);
  out += " active_rules=" +
         std::to_string(summary.active_rule_count);
  out += " excluded_rules=" +
         std::to_string(summary.excluded_rule_count);
  out += " diagnostics=" +
         std::to_string(summary.diagnostic_count);
  out += " authored_only=true";
  out += " registry=68 i18n=114 cjk_merge=359";
  out += " real_audio_output=NOT_DONE";
  out += " listening=NOT_DONE";
  out += " persistence=NOT_DONE";
  out += " real_window=NOT_VERIFIED";
  out += " real_click=NOT_VERIFIED";
  out += " gpu=NOT_VERIFIED";
  return out;
}

// ---- Section render --------------------------------
// English copy matching the Audio panel; drawn
// inside draw_audio below the audio60 editor.
// Controls edit through the transactional API
// above; the canvas draws one meter strip per bus
// (authored preview level, ducking reduction at
// preview levels, mute/solo/audible state), the
// diagnostic list names every diagnostic, and the
// tables draw bus and rule rows. Authored data
// only: nothing is played or metered from a device
// and nothing is persisted (NOT_DONE).

struct Probe149 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t bus_count = 0;
  std::size_t rule_count = 0;
  std::size_t audible_count = 0;
  std::size_t active_rule_count = 0;
  std::size_t excluded_rule_count = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  Summary149 summary;
  std::vector<BusRow149> bus_rows;
  std::vector<RuleRow149> rule_rows;
  std::vector<Diagnostic149> diagnostics;
};

struct SectionResult149 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t bus_rows_shown = 0;
  std::size_t rule_rows_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t meter_strips_shown = 0;
};

namespace detail {
inline void apply_edit149(State149* state,
                          const std::string& error,
                          const std::string& status) {
  state->last_error = error;
  if (error.empty()) state->last_status = status;
}
inline void status_text149(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "ok");
  } else {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", status.c_str());
    ImGui::PopStyleColor();
  }
}
inline std::string unique_id149(const State149& state,
                                const char* prefix) {
  for (int n = 1;; ++n) {
    const std::string id =
        std::string(prefix) + "_" + std::to_string(n);
    if (find_bus149(state, id) == nullptr &&
        find_rule149(state, id) == nullptr)
      return id;
  }
}
}  // namespace detail

inline SectionResult149 render_section149(
    State149* state, Probe149* probe = nullptr) {
  SectionResult149 result;
  Probe149 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe149();
  if (state == nullptr) {
    result.error =
        detail::err149("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Mixer buses / ducking (authored only)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Mixer buses / ducking (authored only)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Audio; authored_only, real audio "
      "output NOT_DONE, listening NOT_DONE, "
      "persistence NOT_DONE, real window "
      "NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo"))
    detail::apply_edit149(
        state, load_demo149(state),
        "loaded authored demo (7 buses, 7 ducking "
        "rules, 4 named diagnostics, nothing played)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear"))
    detail::apply_edit149(
        state, clear149(state),
        "cleared to the master bus only");
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Bus")) {
    Bus149 bus;
    bus.id = detail::unique_id149(*state, "bus");
    bus.kind = BusKind149::Custom;
    bus.parent_id = kMasterBus149;
    bus.gain_db = -6.0;
    bus.preview_level_db = -18.0;
    detail::apply_edit149(state, add_bus149(state, bus),
                          "added bus " + bus.id);
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Ducking Rule")) {
    // First legal trigger->target pair with no rule
    // yet, no self-ducking and no reverse rule.
    bool placed = false;
    for (const Bus149& trigger : state->buses) {
      if (placed) break;
      for (const Bus149& target : state->buses) {
        if (trigger.id == target.id) continue;
        bool clash = false;
        for (const Rule149& rule : state->rules)
          if ((rule.trigger_bus == trigger.id &&
               rule.target_bus == target.id) ||
              (rule.trigger_bus == target.id &&
               rule.target_bus == trigger.id))
            clash = true;
        if (clash) continue;
        Rule149 rule;
        rule.id = detail::unique_id149(*state, "duck");
        rule.trigger_bus = trigger.id;
        rule.target_bus = target.id;
        detail::apply_edit149(
            state, add_rule149(state, rule),
            "added ducking rule " + rule.id + " (" +
                trigger.id + " -> " + target.id + ")");
        placed = true;
        break;
      }
    }
    if (!placed)
      detail::apply_edit149(
          state,
          detail::err149("NoLegalDuckingPair", "add_rule"),
          "");
  }
  if (ImGui::SmallButton("Fix First Gain")) {
    const Bus149* illegal = nullptr;
    for (const Bus149& bus : state->buses)
      if (!gain_legal149(bus.gain_db)) {
        illegal = &bus;
        break;
      }
    if (illegal == nullptr) {
      detail::apply_edit149(
          state, detail::err149("NoIllegalGain", "fix_first"),
          "");
    } else {
      const std::string id = illegal->id;
      detail::apply_edit149(
          state, set_bus_gain149(state, id, -6.0),
          "gain of " + id + " set to -6 dB");
    }
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Remove First Orphan Rule")) {
    const Rule149* orphan = nullptr;
    for (const Rule149& rule : state->rules)
      if (detail::rule_orphan149(*state, rule)) {
        orphan = &rule;
        break;
      }
    if (orphan == nullptr) {
      detail::apply_edit149(
          state,
          detail::err149("NoOrphanRule", "remove_first"),
          "");
    } else {
      const std::string id = orphan->id;
      detail::apply_edit149(
          state, remove_rule149(state, id),
          "removed orphan rule " + id);
    }
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Break First Cycle")) {
    const Rule149* member = nullptr;
    for (const Rule149& rule : state->rules)
      if (detail::cycle_partner149(*state, rule) != nullptr) {
        member = &rule;
        break;
      }
    if (member == nullptr) {
      detail::apply_edit149(
          state,
          detail::err149("NoDuckingCycle", "break_first"),
          "");
    } else {
      const std::string id = member->id;
      detail::apply_edit149(
          state, set_rule_enabled149(state, id, false),
          "disabled " + id + " to break the ducking cycle");
    }
  }

  const std::vector<BusRow149> bus_rows = bus_rows149(*state);
  const std::vector<RuleRow149> rule_rows =
      rule_rows149(*state);
  const std::vector<Diagnostic149> diagnostics =
      diagnostics149(*state);
  const Summary149 summary = summary149(*state);
  probe->bus_rows = bus_rows;
  probe->rule_rows = rule_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->bus_count = summary.bus_count;
  probe->rule_count = summary.rule_count;
  probe->audible_count = summary.audible_count;
  probe->active_rule_count = summary.active_rule_count;
  probe->excluded_rule_count = summary.excluded_rule_count;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu buses (%zu audible, %zu muted, %zu solo), "
      "%zu ducking rules (%zu active at preview, %zu "
      "excluded, %zu inactive), %zu diagnostics, "
      "summary %s",
      summary.bus_count, summary.audible_count,
      summary.muted_count, summary.solo_count,
      summary.rule_count, summary.active_rule_count,
      summary.excluded_rule_count,
      summary.inactive_rule_count,
      summary.diagnostic_count, summary.status.c_str());
  ImGui::PopStyleColor();

  // Meter strip canvas: one strip per bus, bar from
  // the authored preview level (-60..0 dB), the
  // ducked-away part drawn darker at the bar tail.
  if (!bus_rows.empty()) {
    const float label_w = 275.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f + strip_h * static_cast<float>(bus_rows.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##mixer149_meters", ImVec2(0.0f, canvas_h), true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float bar_x = origin.x + label_w;
      const float bar_w = std::max(
          80.0f, ImGui::GetContentRegionAvail().x - label_w -
                     130.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "bus (kind, gain, net)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "preview level -60..0 dB, dark tail = "
                    "ducked away");
      for (std::size_t i = 0; i < bus_rows.size(); ++i) {
        const BusRow149& row = bus_rows[i];
        const float y =
            origin.y + 26.0f +
            strip_h * static_cast<float>(i);
        char label[192];
        std::snprintf(
            label, sizeof(label), "%s%s (%s) %.0f net %.0f%s",
            row.depth > 0 ? "  " : "", row.id.c_str(),
            row.kind.c_str(), row.gain_db, row.net_db,
            row.muted ? " MUTED" : row.solo ? " SOLO" : "");
        draw->AddText(
            ImVec2(origin.x + 4.0f +
                       static_cast<float>(
                           std::max(0, row.depth)) *
                           12.0f,
                   y + 7.0f),
            row.audible ? IM_COL32(215, 218, 226, 255)
                        : IM_COL32(150, 120, 110, 255),
            label);
        const ImVec2 bar_min(bar_x, y + 4.0f);
        const ImVec2 bar_max(bar_x + bar_w, y + strip_h - 6.0f);
        draw->AddRectFilled(bar_min, bar_max,
                            IM_COL32(42, 45, 56, 255));
        const double level_fraction =
            meter_fraction149(row.preview_level_db, -60.0, 0.0)
                .value;
        const double ducked_fraction = meter_fraction149(
                                           row.preview_level_db -
                                               row.ducking_db,
                                           -60.0, 0.0)
                                           .value;
        ImU32 colour = IM_COL32(90, 200, 110, 255);
        if (row.preview_level_db > -6.0)
          colour = IM_COL32(230, 90, 80, 255);
        else if (row.preview_level_db > -18.0)
          colour = IM_COL32(240, 200, 90, 255);
        if (!row.audible) colour = IM_COL32(110, 110, 120, 255);
        draw->AddRectFilled(
            bar_min,
            ImVec2(bar_x + bar_w *
                                static_cast<float>(
                                    level_fraction),
                   bar_max.y),
            colour);
        if (row.ducking_db > 0.0)
          draw->AddRectFilled(
              ImVec2(bar_x + bar_w *
                                  static_cast<float>(
                                      ducked_fraction),
                     bar_min.y),
              ImVec2(bar_x + bar_w *
                                  static_cast<float>(
                                      level_fraction),
                     bar_max.y),
              IM_COL32(60, 60, 90, 255));
        draw->AddRect(bar_min, bar_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0,
                      1.0f);
        char level_text[96];
        std::snprintf(level_text, sizeof(level_text),
                      "%.0f dB%s", row.preview_level_db,
                      row.ducking_db > 0.0 ? " ducked" : "");
        draw->AddText(ImVec2(bar_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255),
                      level_text);
        ++result.meter_strips_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Meter strips: authored preview level per bus "
        "(no device metered); green/yellow/red by "
        "level, grey inaudible, dark tail is the "
        "ducking reduction at preview levels.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic149& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
    }
  }

  // Ducking + meter query: one target bus, one
  // authored trigger level applied to every trigger
  // bus, plus the meter readout of a sine at that
  // level (pure maths, nothing played).
  {
    const Bus149* current =
        find_bus149(*state, state->query_target);
    ImGui::SetNextItemWidth(200.0f);
    if (ImGui::BeginCombo(
            "Query target",
            current == nullptr ? state->query_target.c_str()
                               : current->id.c_str())) {
      for (const BusRow149& row : bus_rows)
        if (ImGui::Selectable(
                row.id.c_str(),
                row.id == state->query_target))
          state->query_target = row.id;
      ImGui::EndCombo();
    }
    ImGui::SameLine();
    ImGui::SetNextItemWidth(180.0f);
    ImGui::SliderFloat("Trigger level (dB)",
                       &state->query_trigger_level_db,
                       -60.0f, 0.0f, "%.1f");
    LevelMap149 levels;
    for (const Bus149& bus : state->buses)
      levels.push_back(std::make_pair(
          bus.id,
          static_cast<double>(
              state->query_trigger_level_db)));
    const DuckingQuery149 duck = ducking_for_bus149(
        *state, state->query_target, levels);
    if (duck.known)
      ImGui::TextDisabled(
          "ducking on %s: %.1f dB (%s)",
          state->query_target.c_str(), duck.reduction_db,
          duck.status.c_str());
    else
      ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f),
                         "ducking withheld: %s",
                         duck.status.c_str());
    const Samples149 sine = synth_sine149(
        static_cast<double>(state->query_trigger_level_db),
        440.0, 48000.0, 4800);
    const Meter149 meter =
        sine.known ? meter149(sine.samples) : Meter149();
    if (meter.known)
      ImGui::TextDisabled(
          "meter of 440 Hz sine at %.1f dB: peak %.2f "
          "dB, RMS %.2f dB, crest %.2f dB, clipped %zu "
          "(pure maths, nothing played)",
          static_cast<double>(
              state->query_trigger_level_db),
          meter.peak_db, meter.rms_db, meter.crest_db,
          meter.clipped_count);
  }

  // Bus rows.
  if (!bus_rows.empty() &&
      ImGui::BeginTable("##mixer149_buses", 8,
                        ImGuiTableFlags_Borders |
                            ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn(
        "Bus", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Kind", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Parent", ImGuiTableColumnFlags_WidthFixed, 120.0f);
    ImGui::TableSetupColumn(
        "Gain dB", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Effective", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Ducking", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Net dB", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const BusRow149& row : bus_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::Text("%s%s%s", row.id.c_str(),
                  row.muted ? " muted" : "",
                  row.solo ? " solo" : "");
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.kind.c_str());
      ImGui::TableSetColumnIndex(2);
      if (row.parent_id.empty())
        ImGui::TextDisabled("(root)");
      else
        ImGui::Text("%s depth %d", row.parent_id.c_str(),
                    row.depth);
      ImGui::TableSetColumnIndex(3);
      if (gain_legal149(row.gain_db))
        ImGui::Text("%.1f", row.gain_db);
      else
        ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f),
                           "%.1f ILLEGAL", row.gain_db);
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%.1f", row.effective_gain_db);
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%.1f", row.ducking_db);
      ImGui::TableSetColumnIndex(6);
      ImGui::Text("%.1f%s", row.net_db,
                  row.audible ? "" : " inaudible");
      ImGui::TableSetColumnIndex(7);
      detail::status_text149(row.status);
      ++result.bus_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Rule rows; orphan / self / cycle named.
  if (rule_rows.empty()) {
    ImGui::TextDisabled(
        "No ducking rules; load the authored demo "
        "above (none is invented)");
  } else if (ImGui::BeginTable(
                 "##mixer149_rules", 7,
                 ImGuiTableFlags_Borders |
                     ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn(
        "Rule", ImGuiTableColumnFlags_WidthFixed, 210.0f);
    ImGui::TableSetupColumn(
        "Trigger -> target",
        ImGuiTableColumnFlags_WidthFixed, 200.0f);
    ImGui::TableSetupColumn(
        "Threshold", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Reduction", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Attack/hold/release ms",
        ImGuiTableColumnFlags_WidthFixed, 190.0f);
    ImGui::TableSetupColumn(
        "At preview", ImGuiTableColumnFlags_WidthFixed,
        110.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const RuleRow149& row : rule_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.id.c_str());
      ImGui::TableSetColumnIndex(1);
      if (row.orphan)
        ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f),
                           "%s -> %s (missing)",
                           row.trigger_bus.c_str(),
                           row.target_bus.c_str());
      else
        ImGui::Text("%s -> %s", row.trigger_bus.c_str(),
                    row.target_bus.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%.1f dB", row.threshold_db);
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%.1f dB", row.reduction_db);
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%.0f/%.0f/%.0f", row.attack_ms,
                  row.hold_ms, row.release_ms);
      ImGui::TableSetColumnIndex(5);
      ImGui::TextUnformatted(
          row.active_at_preview
              ? "active"
              : (row.orphan || row.self_ducking ||
                         row.in_cycle
                     ? "excluded"
                     : row.enabled ? "inactive"
                                   : "disabled"));
      ImGui::TableSetColumnIndex(6);
      detail::status_text149(row.status);
      ++result.rule_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!state->last_error.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.45f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", state->last_error.c_str());
    ImGui::PopStyleColor();
  } else if (!state->last_status.empty()) {
    ImGui::TextDisabled("%s", state->last_status.c_str());
  }
  probe->footer = describe149(*state);
  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::mixer149
