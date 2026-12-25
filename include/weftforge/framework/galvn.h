#pragma once

// WEFTFORGE framework: gal_vn runtime carrier
// (B13-01, WF-M7-BATCH12-DECISION-001). Real narrative
// session: story graph of line/choice/ending-gate/
// ending nodes, declared variables with effects and
// choice conditions, affinity-gated multi-ending
// resolution, backlog, snapshot rollback, editable
// ending thresholds, versioned save, evidence summary
// for the five-loop gate. Not a dialogue-box assembly:
// branch state, conditions, and ending resolution are
// runtime logic with named rejections.
// Boundary: single-player narrative logic carrier;
// rendering, voice, localization assets, and per-class
// shipping package are separate NOT VERIFIED items.

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "weftforge/core/result.h"

namespace wf::framework {

struct GalVnConfig {
  std::int64_t true_end_affinity = 30;  // >= good, > 0
  std::int64_t good_end_affinity = 15;  // >= 0
  Status validate() const;
};

struct GalVnEffect {
  std::string var;        // must be declared
  std::int64_t delta = 0;
};

struct GalVnChoice {
  std::string label;
  std::string target;             // node id
  std::string condition_var;      // empty = unconditional
  std::int64_t condition_min = 0; // var >= condition_min
  std::vector<GalVnEffect> effects;
};

enum class GalVnNodeKind : std::uint32_t {
  Line = 0,       // speaker/text, advance to next
  Choice = 1,     // must choose; advance is rejected
  EndingGate = 2, // resolves by affinity thresholds
  Ending = 3,     // terminal, sticky
};

struct GalVnNode {
  std::string id;
  GalVnNodeKind kind = GalVnNodeKind::Line;
  std::string speaker;  // Line
  std::string text;     // Line
  std::string next;     // Line target
  std::vector<GalVnChoice> choices;      // Choice
  std::string gate_var = "affinity";     // EndingGate
  std::string gate_true, gate_good, gate_normal;
  std::string ending_id;                 // Ending
  std::vector<GalVnEffect> on_enter;
};

struct GalVnStoryDesc {
  GalVnConfig config;
  std::map<std::string, std::int64_t> initial_vars;
  std::vector<GalVnNode> nodes;
  std::string start_node;
  Status validate() const;
  const GalVnNode* find(const std::string& id) const;
};

// Default carrier story: three affinity choices, one
// conditional choice, ending gate -> true/good/normal.
GalVnStoryDesc galvn_default_story();

enum class GalVnPhase : std::uint32_t {
  Playing = 0,
  Ended = 1,
};
const char* to_string(GalVnPhase phase);

class GalVnSession {
 public:
  static Result<GalVnSession> create(const GalVnStoryDesc& desc);
  // Line -> next. Choice node: named rejection (must
  // choose). Ending: sticky no-op. Illegal transitions
  // leave state untouched.
  Status advance();
  // Choice node only; index/condition validated, named
  // rejection leaves state untouched (no half-commit).
  Status choose(std::size_t index);
  // Snapshot rollback: restore state `count` transitions
  // back (node, vars, steps, backlog truncated).
  Status rollback(std::size_t count);
  Status restart();
  // Editable loop: validated threshold edit; illegal
  // edit named rejection, running config retained.
  Status apply_config_edit(const GalVnConfig& config);
  const GalVnConfig& config() const { return desc_.config; }
  GalVnPhase phase() const { return phase_; }
  const std::string& current_node() const { return current_; }
  const GalVnNode& node() const;
  const std::string& ending_id() const { return ending_id_; }
  std::int64_t var(const std::string& name) const;
  const std::map<std::string, std::int64_t>& vars() const {
    return vars_;
  }
  std::uint64_t steps() const { return steps_; }
  std::size_t history_depth() const { return history_.size(); }
  const std::vector<std::string>& backlog() const {
    return backlog_;
  }
  bool choice_available(std::size_t index) const;
  std::uint64_t state_hash() const;

  // Save loop: versioned text + FNV-1a checksum,
  // includes rollback history. Corrupt input is a named
  // rejection; live session untouched.
  std::string serialize_save() const;
  Status load_save(const std::string& text);

  // Cross-session binary persistence (owner-approved
  // 2026-12-17, accelerated; slice 3, first logic
  // carrier). Versioned binary state (magic+version+
  // CRC32 via core serialization); supported version
  // is exactly 1. Carries the full story description
  // plus session state, backlog, and rollback history,
  // so a fresh process/session reconstructs without
  // the original desc. Unknown/future/legacy versions,
  // corruption, and invalid fields are named
  // rejections and retain current state. save_state
  // writes via the core atomic helper (temp+fsync+
  // rename, never a torn target). The text save above
  // remains for compatibility; READY NONE unchanged.
  static constexpr std::uint32_t kStateMagic = 0x5746564Eu;  // "WFVN"
  static constexpr std::uint32_t kStateVersion = 1;
  std::vector<std::uint8_t> serialize_state() const;
  Status restore_state(const std::vector<std::uint8_t>& bytes);
  Status save_state(const std::string& path) const;
  Status load_state(const std::string& path);
  std::string evidence_summary() const;

 private:
  struct Snapshot {
    std::string current;
    std::map<std::string, std::int64_t> vars;
    std::uint64_t steps = 0;
    std::size_t backlog_size = 0;
    GalVnPhase phase = GalVnPhase::Playing;
    std::string ending_id;
  };
  GalVnSession() = default;
  void reset_state();
  Status enter(const std::string& id);
  void push_history();
  GalVnStoryDesc desc_;
  std::string current_;
  std::map<std::string, std::int64_t> vars_;
  std::vector<std::string> backlog_;
  std::vector<Snapshot> history_;
  GalVnPhase phase_ = GalVnPhase::Playing;
  std::string ending_id_;
  std::uint64_t steps_ = 0;
};

}  // namespace wf::framework
