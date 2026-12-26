#pragma once

// Shuttleforge <-> ADNL integration interface (fifty-first cut,
// 2026-12-26). Interface + mock ONLY: no real brain is connected,
// no training pipeline, personalized training is postponed by
// owner decision. Three ports: perception in (structured scene /
// entities / events), action out (move / interact / dialogue
// intent), memory read/write; plus a trajectory event log format.
//
// RED LINES (docs/design/ADNL_INTEGRATION_SPEC.md):
//  - An individual's checkpoint and memory are NEVER public:
//    export-for-publication requests are denied by construction.
//  - Provenance is mandatory and separated: native vs imported
//    base vs scaffolding/organ; imported capability is never
//    reported as native development.
//  - One continuous individual: memory is never silently reset,
//    evicted or swapped; a full store rejects, it does not drop.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace wf::adnl {

struct Vec3 {
  float x = 0.0f, y = 0.0f, z = 0.0f;
  bool finite() const {
    return std::isfinite(x) && std::isfinite(y) && std::isfinite(z);
  }
  float distance_to(const Vec3& o) const {
    const float dx = x - o.x, dy = y - o.y, dz = z - o.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
  }
};

// ---- provenance --------------------------------------------------
enum class SourceKind { Native, ImportedBase, ScaffoldOrgan, Mock };
inline const char* source_kind_name(SourceKind k) {
  switch (k) {
    case SourceKind::Native: return "native";
    case SourceKind::ImportedBase: return "imported_base";
    case SourceKind::ScaffoldOrgan: return "scaffold_organ";
    case SourceKind::Mock: return "mock";
  }
  return "?";
}
struct Provenance {
  SourceKind kind = SourceKind::Mock;
  std::string base_model;   // required iff ImportedBase
  std::string license;      // required iff ImportedBase
  std::string checkpoint_id;  // opaque; never a public artifact
  bool checkpoint_public = false;  // must stay false (red line)
  std::string validate() const {
    if (checkpoint_public) return "checkpoint_must_never_be_public";
    if (kind == SourceKind::ImportedBase) {
      if (base_model.empty()) return "imported_base_model_missing";
      if (license.empty()) return "imported_license_missing";
    }
    if (kind == SourceKind::Native && !base_model.empty())
      return "native_must_not_claim_base_model";
    return "";
  }
};

// ---- perception in ----------------------------------------------
enum class EntityKind { Agent, Character, Object, Item, Door, Zone,
                        Unknown };
inline const char* entity_kind_name(EntityKind k) {
  switch (k) {
    case EntityKind::Agent: return "agent";
    case EntityKind::Character: return "character";
    case EntityKind::Object: return "object";
    case EntityKind::Item: return "item";
    case EntityKind::Door: return "door";
    case EntityKind::Zone: return "zone";
    case EntityKind::Unknown: return "unknown";
  }
  return "?";
}
struct EntityPercept {
  std::uint64_t id = 0;
  EntityKind kind = EntityKind::Unknown;
  std::string label;        // human-readable, may be empty
  Vec3 position;
  float radius = 0.5f;
  bool interactable = false;
  bool visible = true;
  std::string validate() const {
    if (id == 0) return "entity_id_zero";
    if (!position.finite()) return "entity_position_not_finite";
    if (!std::isfinite(radius) || radius < 0.0f) return "entity_radius";
    return "";
  }
};
enum class PerceptEventKind { Speech, Sound, Touch, WorldChange,
                              TaskHint, System };
inline const char* percept_event_name(PerceptEventKind k) {
  switch (k) {
    case PerceptEventKind::Speech: return "speech";
    case PerceptEventKind::Sound: return "sound";
    case PerceptEventKind::Touch: return "touch";
    case PerceptEventKind::WorldChange: return "world_change";
    case PerceptEventKind::TaskHint: return "task_hint";
    case PerceptEventKind::System: return "system";
  }
  return "?";
}
struct PerceptEvent {
  PerceptEventKind kind = PerceptEventKind::System;
  std::uint64_t source_entity = 0;  // 0 = none
  std::string text;                 // speech / description
  Vec3 position;
  float salience = 0.5f;            // 0..1
  std::string validate() const {
    if (!position.finite()) return "event_position_not_finite";
    if (!std::isfinite(salience) || salience < 0.0f || salience > 1.0f)
      return "event_salience_range";
    if (text.size() > 4096) return "event_text_too_long";
    return "";
  }
};
struct ScenePercept {
  std::uint64_t tick = 0;
  double time_seconds = 0.0;
  std::string scene_id;
  std::uint64_t agent_entity = 0;
  Vec3 agent_position;
  float agent_yaw_deg = 0.0f;
  std::vector<EntityPercept> entities;
  std::vector<PerceptEvent> events;
  Provenance provenance;
  std::string validate() const {
    if (scene_id.empty()) return "scene_id_empty";
    if (!agent_position.finite() || !std::isfinite(agent_yaw_deg) ||
        !std::isfinite(time_seconds) || time_seconds < 0.0)
      return "agent_pose_not_finite";
    if (std::string e = provenance.validate(); !e.empty()) return e;
    for (const auto& e : entities)
      if (std::string err = e.validate(); !err.empty()) return err;
    for (const auto& e : events)
      if (std::string err = e.validate(); !err.empty()) return err;
    return "";
  }
  const EntityPercept* find_entity(std::uint64_t id) const {
    for (const auto& e : entities)
      if (e.id == id) return &e;
    return nullptr;
  }
  const EntityPercept* nearest_interactable() const {
    const EntityPercept* best = nullptr;
    float best_d = 0.0f;
    for (const auto& e : entities) {
      if (!e.interactable || !e.visible || e.id == agent_entity) continue;
      const float d = agent_position.distance_to(e.position);
      if (best == nullptr || d < best_d) { best = &e; best_d = d; }
    }
    return best;
  }
};

// ---- action out ---------------------------------------------------
enum class ActionKind { Wait, MoveTo, LookAt, Interact, Speak, UseItem };
inline const char* action_kind_name(ActionKind k) {
  switch (k) {
    case ActionKind::Wait: return "wait";
    case ActionKind::MoveTo: return "move_to";
    case ActionKind::LookAt: return "look_at";
    case ActionKind::Interact: return "interact";
    case ActionKind::Speak: return "speak";
    case ActionKind::UseItem: return "use_item";
  }
  return "?";
}
struct ActionIntent {
  ActionKind kind = ActionKind::Wait;
  std::uint64_t target_entity = 0;  // Interact/UseItem/LookAt
  Vec3 target_position;             // MoveTo/LookAt
  std::string text;                 // Speak (dialogue intent)
  float speed_scale = 1.0f;         // MoveTo, 0..2
  float confidence = 1.0f;          // 0..1, agent-reported
  std::string rationale;            // short, logged, may be empty
  std::string validate(const ScenePercept* scene = nullptr) const {
    if (!target_position.finite()) return "target_not_finite";
    if (!std::isfinite(confidence) || confidence < 0.0f ||
        confidence > 1.0f)
      return "confidence_range";
    if (!std::isfinite(speed_scale) || speed_scale < 0.0f ||
        speed_scale > 2.0f)
      return "speed_scale_range";
    if (text.size() > 2048) return "speak_text_too_long";
    switch (kind) {
      case ActionKind::Interact:
      case ActionKind::UseItem:
        if (target_entity == 0) return "target_entity_required";
        break;
      case ActionKind::Speak:
        if (text.empty()) return "speak_text_empty";
        break;
      default: break;
    }
    if (scene != nullptr && target_entity != 0 &&
        scene->find_entity(target_entity) == nullptr)
      return "target_entity_not_in_scene";
    return "";
  }
};

// ---- memory read/write -------------------------------------------
enum class MemoryKind { Episodic, Semantic, Procedural };
inline const char* memory_kind_name(MemoryKind k) {
  switch (k) {
    case MemoryKind::Episodic: return "episodic";
    case MemoryKind::Semantic: return "semantic";
    case MemoryKind::Procedural: return "procedural";
  }
  return "?";
}
enum class MemoryVisibility { PrivateAgent };  // only value, by design
struct MemoryRecord {
  std::uint64_t id = 0;  // store-assigned on write when 0
  MemoryKind kind = MemoryKind::Episodic;
  std::string text;
  float importance = 0.5f;  // 0..1
  std::uint64_t created_tick = 0;
  Provenance provenance;
  MemoryVisibility visibility = MemoryVisibility::PrivateAgent;
  std::string validate() const {
    if (text.empty()) return "memory_text_empty";
    if (text.size() > 8192) return "memory_text_too_long";
    if (!std::isfinite(importance) || importance < 0.0f ||
        importance > 1.0f)
      return "memory_importance_range";
    return provenance.validate();
  }
};
struct MemoryQuery {
  std::string keyword;  // substring, case-sensitive; empty = all
  std::optional<MemoryKind> kind;
  std::size_t limit = 16;
};
class IMemoryStore {
 public:
  virtual ~IMemoryStore() = default;
  // Returns assigned id, or 0 with *error set. Never evicts.
  virtual std::uint64_t write(MemoryRecord rec, std::string* error) = 0;
  virtual std::vector<MemoryRecord> read(const MemoryQuery& q) const = 0;
  virtual std::size_t size() const = 0;
};
class InMemoryMemoryStore final : public IMemoryStore {
 public:
  explicit InMemoryMemoryStore(std::size_t capacity = 100000)
      : capacity_(capacity) {}
  std::uint64_t write(MemoryRecord rec, std::string* error) override {
    auto fail = [&](const std::string& e) -> std::uint64_t {
      if (error != nullptr) *error = e;
      return 0;
    };
    if (std::string e = rec.validate(); !e.empty()) return fail(e);
    if (records_.size() >= capacity_)
      return fail("memory_store_full_no_silent_eviction");
    if (rec.id == 0) rec.id = next_id_++;
    else if (rec.id >= next_id_) next_id_ = rec.id + 1;
    for (const auto& r : records_)
      if (r.id == rec.id) return fail("memory_id_duplicate");
    records_.push_back(std::move(rec));
    return records_.back().id;
  }
  std::vector<MemoryRecord> read(const MemoryQuery& q) const override {
    std::vector<MemoryRecord> out;
    for (const auto& r : records_) {
      if (q.kind && r.kind != *q.kind) continue;
      if (!q.keyword.empty() &&
          r.text.find(q.keyword) == std::string::npos)
        continue;
      out.push_back(r);
    }
    std::sort(out.begin(), out.end(),
              [](const MemoryRecord& a, const MemoryRecord& b) {
                if (a.importance != b.importance)
                  return a.importance > b.importance;
                return a.id < b.id;
              });
    if (out.size() > q.limit) out.resize(q.limit);
    return out;
  }
  std::size_t size() const override { return records_.size(); }
  std::size_t capacity() const { return capacity_; }

 private:
  std::size_t capacity_;
  std::uint64_t next_id_ = 1;
  std::vector<MemoryRecord> records_;
};

// Publication/export gate: checkpoint + memory are never public.
enum class ExportPurpose { PrivateBackup, PublicRelease, ResearchShare };
inline std::string authorize_export(ExportPurpose purpose,
                                    bool includes_checkpoint_or_memory) {
  if (includes_checkpoint_or_memory &&
      purpose != ExportPurpose::PrivateBackup)
    return "denied_checkpoint_memory_never_public";
  return "";  // allowed
}

// ---- ports ---------------------------------------------------------
class IPerceptionSource {
 public:
  virtual ~IPerceptionSource() = default;
  virtual std::optional<ScenePercept> next_percept() = 0;
};
class IActionSink {
 public:
  virtual ~IActionSink() = default;
  // Returns "" on accept, named error otherwise.
  virtual std::string submit(const ActionIntent& action,
                             const ScenePercept& scene) = 0;
};
class IAdnlAgent {
 public:
  virtual ~IAdnlAgent() = default;
  virtual Provenance provenance() const = 0;
  virtual ActionIntent step(const ScenePercept& percept,
                            IMemoryStore& memory) = 0;
};

// Deterministic mock: proves the ports, is NOT a brain and must
// never be reported as one (provenance kind = Mock).
class MockAdnlAgent final : public IAdnlAgent {
 public:
  Provenance provenance() const override {
    return {SourceKind::Mock, "", "", "mock-no-checkpoint", false};
  }
  ActionIntent step(const ScenePercept& percept,
                    IMemoryStore& memory) override {
    ActionIntent a;
    for (const auto& ev : percept.events) {
      if (ev.kind == PerceptEventKind::Speech && !ev.text.empty()) {
        std::string err;
        MemoryRecord rec;
        rec.kind = MemoryKind::Episodic;
        rec.text = "heard: " + ev.text;
        rec.importance = 0.6f;
        rec.created_tick = percept.tick;
        rec.provenance = provenance();
        memory.write(rec, &err);
        a.kind = ActionKind::Speak;
        a.target_entity = ev.source_entity;
        a.text = "[mock] heard you";
        a.confidence = 0.5f;
        a.rationale = "mock_speech_reply";
        return a;
      }
    }
    if (const EntityPercept* near = percept.nearest_interactable()) {
      const float d = percept.agent_position.distance_to(near->position);
      a.target_entity = near->id;
      a.target_position = near->position;
      a.confidence = 0.7f;
      if (d <= near->radius + 1.0f) {
        a.kind = ActionKind::Interact;
        a.rationale = "mock_nearest_in_reach";
      } else {
        a.kind = ActionKind::MoveTo;
        a.rationale = "mock_nearest_interactable";
      }
      return a;
    }
    a.kind = ActionKind::Wait;
    a.rationale = "mock_nothing_perceived";
    return a;
  }
};
class RecordingActionSink final : public IActionSink {
 public:
  std::string submit(const ActionIntent& action,
                     const ScenePercept& scene) override {
    if (std::string e = action.validate(&scene); !e.empty()) return e;
    accepted_.push_back(action);
    return "";
  }
  const std::vector<ActionIntent>& accepted() const { return accepted_; }

 private:
  std::vector<ActionIntent> accepted_;
};

// ---- trajectory event log (JSONL, hash-chained) -------------------
struct TrajectoryEvent {
  std::uint64_t seq = 0;   // 1-based, strictly increasing
  std::uint64_t tick = 0;
  std::string kind;        // percept|action|memory_write|system
  std::string summary;
  std::uint64_t prev_hash = 0;
  std::uint64_t hash = 0;  // FNV-1a over canonical line w/o hash
};
inline std::string json_escape(const std::string& s) {
  std::string out;
  for (unsigned char c : s) {
    switch (c) {
      case '"': out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default:
        if (c < 0x20) {
          char buf[8];
          std::snprintf(buf, sizeof(buf), "\\u%04x", c);
          out += buf;
        } else {
          out += static_cast<char>(c);
        }
    }
  }
  return out;
}
inline std::uint64_t fnv1a64(const std::string& s) {
  std::uint64_t h = 1469598103934665603ull;
  for (unsigned char c : s) {
    h ^= c;
    h *= 1099511628211ull;
  }
  return h;
}
inline std::string trajectory_canonical(const TrajectoryEvent& e) {
  return std::to_string(e.seq) + "|" + std::to_string(e.tick) + "|" +
         e.kind + "|" + e.summary + "|" + std::to_string(e.prev_hash);
}
class TrajectoryLog {
 public:
  TrajectoryEvent append(std::uint64_t tick, const std::string& kind,
                         const std::string& summary) {
    TrajectoryEvent e;
    e.seq = events_.size() + 1;
    e.tick = tick;
    e.kind = kind;
    e.summary = summary;
    e.prev_hash = events_.empty() ? 0 : events_.back().hash;
    e.hash = fnv1a64(trajectory_canonical(e));
    events_.push_back(e);
    return e;
  }
  const std::vector<TrajectoryEvent>& events() const { return events_; }
  std::string to_jsonl() const {
    std::string out;
    for (const auto& e : events_) {
      out += "{\"seq\":" + std::to_string(e.seq) +
             ",\"tick\":" + std::to_string(e.tick) + ",\"kind\":\"" +
             json_escape(e.kind) + "\",\"summary\":\"" +
             json_escape(e.summary) +
             "\",\"prev_hash\":" + std::to_string(e.prev_hash) +
             ",\"hash\":" + std::to_string(e.hash) + "}\n";
    }
    return out;
  }
  // Re-derives seq order + hash chain; "" = intact.
  static std::string verify(const std::vector<TrajectoryEvent>& evts) {
    std::uint64_t prev = 0;
    for (std::size_t i = 0; i < evts.size(); ++i) {
      const auto& e = evts[i];
      if (e.seq != i + 1) return "seq_gap_or_reorder";
      if (e.prev_hash != prev) return "prev_hash_mismatch";
      if (e.hash != fnv1a64(trajectory_canonical(e))) return "hash_mismatch";
      prev = e.hash;
    }
    return "";
  }

 private:
  std::vector<TrajectoryEvent> events_;
};

// ---- session config: training postponed ---------------------------
struct AdnlSessionConfig {
  std::string agent_id;
  std::string individual_name;  // display only; identity = checkpoint
  bool training_enabled = false;
  bool personalized_training_enabled = false;  // postponed (owner)
  std::string validate() const {
    if (agent_id.empty()) return "agent_id_empty";
    if (training_enabled || personalized_training_enabled)
      return "training_postponed_interface_only_this_cut";
    return "";
  }
};

}  // namespace wf::adnl
