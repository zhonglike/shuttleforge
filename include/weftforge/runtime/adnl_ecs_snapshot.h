#pragma once

// Shuttleforge ECS <-> ADNL perception snapshot demo layer
// (fifty-second cut, 2026-12-26). Chosen over extending
// adnl_bridge.h: the bridge header stays the pure interface
// (ports + mock + red lines, fifty-first cut); this header is
// the engine-side adapter that (a) builds a ScenePercept
// snapshot from a real wf::ecs::World (entities + components),
// (b) feeds it to the mock agent, and (c) writes the returned
// ActionIntent back into ECS components (MoveTo moves the
// agent Transform, Interact/UseItem stamp interact state,
// Speak records speech-out, LookAt turns yaw). Every step is
// appended to the hash-chained TrajectoryLog (summaries only).
//
// Honest scope / red lines (unchanged from the spec):
//  - provenance is Mock: this is NOT a real brain, NOT
//    connected to the ADNL individual, NOT development
//    evidence. run_ecs_mock_episode refuses any non-Mock
//    agent by name (real brain NOT_CONNECTED this cut).
//  - checkpoint/memory never public: authorize_export gate
//    and Provenance::validate are re-checked here; the
//    trajectory summary never carries memory text or
//    checkpoint identifiers.
//  - training stays refused: AdnlSessionConfig with training
//    or personalized training on is rejected before any step.
//  - MoveTo here is a capped straight-line transform step for
//    the demo, NOT pathfinding/animation/physics.

#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "weftforge/framework/ecs.h"
#include "weftforge/runtime/adnl_bridge.h"

namespace wf::adnl {

// ---- ECS components (registered by name) ---------------------
struct EcsTransform {
  Vec3 position;
  float yaw_deg = 0.0f;
};
struct EcsPerceptible {
  EntityKind kind = EntityKind::Unknown;
  std::string label;
  float radius = 0.5f;
  bool interactable = false;
  bool visible = true;
};
struct EcsInteractState {
  bool interacted = false;
  std::uint64_t interact_count = 0;
  std::uint64_t last_interact_tick = 0;
};
struct EcsSpeechOut {
  std::string last_text;
  std::uint64_t speak_count = 0;
  std::uint64_t last_speak_tick = 0;
};

// Percept ids encode the generational handle so a stale /
// recycled ECS entity can never alias a live percept id:
// id = (generation << 32) | (index + 1); id 0 stays "none".
inline std::uint64_t ecs_percept_id(ecs::Entity e) {
  return (static_cast<std::uint64_t>(e.generation) << 32) |
         static_cast<std::uint64_t>(e.index + 1u);
}
inline ecs::Entity ecs_entity_from_percept_id(std::uint64_t id) {
  if (id == 0) return ecs::kNullEntity;
  return ecs::Entity{static_cast<std::uint32_t>(id & 0xffffffffull) - 1u,
                     static_cast<std::uint32_t>(id >> 32)};
}

// Idempotent: already-registered components are left alone.
inline std::string register_ecs_snapshot_components(ecs::World& world) {
  auto reg = [&world](auto tag, const char* name) -> std::string {
    using T = decltype(tag);
    if (world.component_id<T>() != ecs::kInvalidComponent) return "";
    auto [id, err] = world.template register_component<T>(name);
    if (err != ecs::EcsError::None || id == ecs::kInvalidComponent)
      return std::string("ecs_component_register_failed:") + name;
    return "";
  };
  if (std::string e = reg(EcsTransform{}, "wf.adnl.Transform"); !e.empty())
    return e;
  if (std::string e = reg(EcsPerceptible{}, "wf.adnl.Perceptible");
      !e.empty())
    return e;
  if (std::string e = reg(EcsInteractState{}, "wf.adnl.InteractState");
      !e.empty())
    return e;
  return reg(EcsSpeechOut{}, "wf.adnl.SpeechOut");
}

// ---- perception source: ECS world -> ScenePercept ------------
class EcsPerceptionSource final : public IPerceptionSource {
 public:
  EcsPerceptionSource(const ecs::World& world, ecs::Entity agent,
                      std::string scene_id)
      : world_(world), agent_(agent), scene_id_(std::move(scene_id)) {}

  void queue_event(PerceptEvent ev) { pending_events_.push_back(std::move(ev)); }
  const std::string& last_error() const { return last_error_; }

  std::optional<ScenePercept> next_percept() override {
    last_error_.clear();
    if (scene_id_.empty()) {
      last_error_ = "ecs_snapshot_scene_id_empty";
      return std::nullopt;
    }
    if (!world_.alive(agent_)) {
      last_error_ = "ecs_snapshot_agent_stale";
      return std::nullopt;
    }
    const EcsTransform* agent_tf = world_.get<EcsTransform>(agent_);
    if (agent_tf == nullptr) {
      last_error_ = "ecs_snapshot_agent_transform_missing";
      return std::nullopt;
    }
    ScenePercept scene;
    scene.tick = world_.tick();
    scene.time_seconds = static_cast<double>(world_.tick()) * 0.1;
    scene.scene_id = scene_id_;
    scene.agent_entity = ecs_percept_id(agent_);
    scene.agent_position = agent_tf->position;
    scene.agent_yaw_deg = agent_tf->yaw_deg;
    // The snapshot itself is engine scaffolding feeding a mock;
    // provenance Mock, never native/imported brain capability.
    scene.provenance = {SourceKind::Mock, "", "", "mock-no-checkpoint",
                        false};
    ecs::QuerySpec spec;
    spec.with = {world_.component_id<EcsTransform>(),
                 world_.component_id<EcsPerceptible>()};
    ecs::QueryResult q = world_.query(spec);
    if (q.error != ecs::EcsError::None) {
      last_error_ = "ecs_snapshot_query_failed";
      return std::nullopt;
    }
    for (ecs::Entity e : q.entities) {  // index order, stable
      const EcsTransform* tf = world_.get<EcsTransform>(e);
      const EcsPerceptible* p = world_.get<EcsPerceptible>(e);
      EntityPercept ep;
      ep.id = ecs_percept_id(e);
      ep.kind = (e == agent_) ? EntityKind::Agent : p->kind;
      ep.label = p->label;
      ep.position = tf->position;
      ep.radius = p->radius;
      ep.interactable = p->interactable && e != agent_;
      ep.visible = p->visible;
      scene.entities.push_back(std::move(ep));
    }
    scene.events = pending_events_;
    pending_events_.clear();
    if (std::string err = scene.validate(); !err.empty()) {
      last_error_ = "ecs_snapshot_invalid:" + err;
      return std::nullopt;
    }
    return scene;
  }

 private:
  const ecs::World& world_;
  ecs::Entity agent_;
  std::string scene_id_;
  std::vector<PerceptEvent> pending_events_;
  std::string last_error_;
};

// ---- action sink: ActionIntent -> ECS write-back -------------
struct EcsActionSinkConfig {
  double dt_seconds = 0.1;
  float move_speed_mps = 2.0f;      // capped straight-line step
  float interact_reach_m = 1.0f;    // beyond target radius
};

class EcsActionSink final : public IActionSink {
 public:
  EcsActionSink(ecs::World& world, ecs::Entity agent,
                EcsActionSinkConfig cfg = {})
      : world_(world), agent_(agent), cfg_(cfg) {}

  float last_displacement_m() const { return last_displacement_m_; }
  std::uint64_t applied_count() const { return applied_; }

  // "" on accept (ECS mutated as described); named refusal
  // otherwise, with no ECS mutation on refusal.
  std::string submit(const ActionIntent& action,
                     const ScenePercept& scene) override {
    last_displacement_m_ = 0.0f;
    if (std::string e = action.validate(&scene); !e.empty())
      return "ecs_action_invalid:" + e;
    if (!world_.alive(agent_)) return "ecs_action_agent_stale";
    EcsTransform* tf = world_.get<EcsTransform>(agent_);
    if (tf == nullptr) return "ecs_action_agent_transform_missing";
    if (!std::isfinite(cfg_.dt_seconds) || cfg_.dt_seconds <= 0.0 ||
        !std::isfinite(cfg_.move_speed_mps) || cfg_.move_speed_mps < 0.0f)
      return "ecs_action_sink_config_invalid";

    switch (action.kind) {
      case ActionKind::Wait:
        break;
      case ActionKind::MoveTo: {
        const float dist = tf->position.distance_to(action.target_position);
        const float cap = cfg_.move_speed_mps * action.speed_scale *
                          static_cast<float>(cfg_.dt_seconds);
        if (dist > 1e-6f) {
          const float step = dist < cap ? dist : cap;
          const float s = step / dist;
          tf->position.x += (action.target_position.x - tf->position.x) * s;
          tf->position.y += (action.target_position.y - tf->position.y) * s;
          tf->position.z += (action.target_position.z - tf->position.z) * s;
          tf->yaw_deg = yaw_toward(tf->position, action.target_position,
                                   tf->yaw_deg);
          last_displacement_m_ = step;
        }
        world_.mark_changed<EcsTransform>(agent_);
        break;
      }
      case ActionKind::LookAt:
        tf->yaw_deg =
            yaw_toward(tf->position, action.target_position, tf->yaw_deg);
        world_.mark_changed<EcsTransform>(agent_);
        break;
      case ActionKind::Interact:
      case ActionKind::UseItem: {
        ecs::Entity target =
            ecs_entity_from_percept_id(action.target_entity);
        if (!world_.alive(target)) return "ecs_action_target_stale";
        const EcsTransform* ttf = world_.get<EcsTransform>(target);
        const EcsPerceptible* tp = world_.get<EcsPerceptible>(target);
        if (ttf == nullptr || tp == nullptr)
          return "ecs_action_target_not_perceptible";
        if (!tp->interactable) return "ecs_action_target_not_interactable";
        const float dist = tf->position.distance_to(ttf->position);
        if (dist > tp->radius + cfg_.interact_reach_m)
          return "ecs_action_interact_out_of_reach:dist=" +
                 std::to_string(dist);
        EcsInteractState state;
        if (const EcsInteractState* old =
                world_.get<EcsInteractState>(target))
          state = *old;
        state.interacted = true;
        state.interact_count += 1;
        state.last_interact_tick = scene.tick;
        if (world_.upsert<EcsInteractState>(target, state) !=
            ecs::EcsError::None)
          return "ecs_action_interact_write_failed";
        break;
      }
      case ActionKind::Speak: {
        EcsSpeechOut speech;
        if (const EcsSpeechOut* old = world_.get<EcsSpeechOut>(agent_))
          speech = *old;
        speech.last_text = action.text;
        speech.speak_count += 1;
        speech.last_speak_tick = scene.tick;
        if (world_.upsert<EcsSpeechOut>(agent_, speech) !=
            ecs::EcsError::None)
          return "ecs_action_speak_write_failed";
        break;
      }
    }
    ++applied_;
    return "";
  }

 private:
  static float yaw_toward(const Vec3& from, const Vec3& to, float fallback) {
    const float dx = to.x - from.x, dz = to.z - from.z;
    if (std::fabs(dx) < 1e-6f && std::fabs(dz) < 1e-6f) return fallback;
    return std::atan2(dx, dz) * 57.29577951308232f;
  }
  ecs::World& world_;
  ecs::Entity agent_;
  EcsActionSinkConfig cfg_;
  float last_displacement_m_ = 0.0f;
  std::uint64_t applied_ = 0;
};

// ---- episode runner: snapshot -> mock -> write-back ----------
struct EcsMockEpisodeConfig {
  std::string scene_id = "ecs_snapshot_demo";
  std::uint64_t steps = 40;
  EcsActionSinkConfig sink;
  AdnlSessionConfig session;  // training must stay off
  // Events injected on the first snapshot only (e.g. speech).
  std::vector<PerceptEvent> initial_events;
};

struct EcsMockEpisodeResult {
  std::string error;  // "" when the episode ran to completion
  Provenance provenance;  // always Mock on a judged result
  std::uint64_t steps_run = 0;
  std::vector<ActionIntent> actions;
  TrajectoryLog trajectory;
  std::string trajectory_verify;  // "" = hash chain intact
  Vec3 final_agent_position;
  float total_displacement_m = 0.0f;
  std::size_t memory_size = 0;
  bool ok() const { return error.empty(); }
};

// One continuous mock episode over the live ECS world. Refuses
// by name (no steps run) on: training enabled, non-Mock agent
// provenance, checkpoint-public provenance, missing agent
// transform, or a snapshot/sink failure mid-episode (steps
// already applied stay applied and are counted honestly).
inline EcsMockEpisodeResult run_ecs_mock_episode(
    ecs::World& world, ecs::Entity agent, IAdnlAgent& brain,
    IMemoryStore& memory, const EcsMockEpisodeConfig& cfg) {
  EcsMockEpisodeResult out;
  out.provenance = brain.provenance();
  if (std::string e = cfg.session.validate(); !e.empty()) {
    out.error = "ecs_episode_refused:" + e;  // training postponed
    return out;
  }
  if (std::string e = out.provenance.validate(); !e.empty()) {
    out.error = "ecs_episode_refused:" + e;
    return out;
  }
  if (out.provenance.kind != SourceKind::Mock) {
    out.error = "ecs_episode_refused:provenance_not_mock:"
                "real_brain_NOT_CONNECTED_this_cut";
    return out;
  }
  if (std::string e = register_ecs_snapshot_components(world);
      !e.empty()) {
    out.error = "ecs_episode_refused:" + e;
    return out;
  }
  EcsPerceptionSource source(world, agent, cfg.scene_id);
  for (const PerceptEvent& ev : cfg.initial_events) source.queue_event(ev);
  EcsActionSink sink(world, agent, cfg.sink);
  out.trajectory.append(world.tick(), "system",
                        "episode_start provenance=mock scene=" +
                            cfg.scene_id);
  for (std::uint64_t i = 0; i < cfg.steps; ++i) {
    std::optional<ScenePercept> scene = source.next_percept();
    if (!scene) {
      out.error = "ecs_episode_snapshot_failed:" + source.last_error();
      break;
    }
    out.trajectory.append(
        scene->tick, "percept",
        "entities=" + std::to_string(scene->entities.size()) +
            " events=" + std::to_string(scene->events.size()) +
            " provenance=mock");
    const std::size_t mem_before = memory.size();
    ActionIntent action = brain.step(*scene, memory);
    if (memory.size() > mem_before)
      out.trajectory.append(scene->tick, "memory_write",
                            "records=" +
                                std::to_string(memory.size()) +
                                " visibility=private_agent");
    if (std::string e = sink.submit(action, *scene); !e.empty()) {
      out.trajectory.append(scene->tick, "action",
                            std::string(action_kind_name(action.kind)) +
                                " refused=" + e);
      out.error = "ecs_episode_action_refused:" + e;
      break;
    }
    out.total_displacement_m += sink.last_displacement_m();
    out.actions.push_back(action);
    out.trajectory.append(
        scene->tick, "action",
        std::string(action_kind_name(action.kind)) +
            " target=" + std::to_string(action.target_entity) +
            " rationale=" + action.rationale);
    ++out.steps_run;
    world.advance_tick();
  }
  if (const EcsTransform* tf = world.get<EcsTransform>(agent))
    out.final_agent_position = tf->position;
  out.memory_size = memory.size();
  out.trajectory_verify = TrajectoryLog::verify(out.trajectory.events());
  if (out.error.empty() && !out.trajectory_verify.empty())
    out.error = "ecs_episode_trajectory_broken:" + out.trajectory_verify;
  return out;
}

}  // namespace wf::adnl
