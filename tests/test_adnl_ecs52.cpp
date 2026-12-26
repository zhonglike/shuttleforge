// ADNL ECS snapshot tests (fifty-second cut, 2026-12-26):
// real wf::ecs::World entities/components -> ScenePercept
// snapshot -> MockAdnlAgent (provenance=Mock, NOT a real
// brain) -> ActionIntent written back into ECS (MoveTo moves
// Transform, Interact stamps interact state, Speak records
// speech-out), hash-chained trajectory verified + tamper
// detected. Red lines: checkpoint/memory never public,
// training always refused, non-Mock provenance refused.
// Self-contained main (single TU, no Catch).
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_adnl_ecs52.cpp -o /tmp/t_adnl_ecs52
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/runtime/adnl_ecs_snapshot.h"

using namespace wf::adnl;
namespace ecs = wf::ecs;

namespace {
int g_checks = 0;
int g_failures = 0;
void check(bool cond, const char* expr, int line) {
  ++g_checks;
  if (!cond) {
    ++g_failures;
    std::printf("FAIL line %d: %s\n", line, expr);
  }
}
#define CHECK(cond) check(static_cast<bool>(cond), #cond, __LINE__)
bool contains(const std::string& h, const char* n) {
  return h.find(n) != std::string::npos;
}
bool near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

struct Fixture {
  ecs::World world;
  ecs::Entity agent, door, rock, key;
  Fixture() {
    register_ecs_snapshot_components(world);
    agent = world.create();
    world.emplace<EcsTransform>(agent, EcsTransform{{0, 0, 0}, 0});
    world.emplace<EcsPerceptible>(
        agent, EcsPerceptible{EntityKind::Agent, "agent", 0.4f, false, true});
    door = world.create();
    world.emplace<EcsTransform>(door, EcsTransform{{3, 0, 0}, 0});
    world.emplace<EcsPerceptible>(
        door, EcsPerceptible{EntityKind::Door, "door", 0.5f, true, true});
    rock = world.create();
    world.emplace<EcsTransform>(rock, EcsTransform{{-2, 0, 1}, 0});
    world.emplace<EcsPerceptible>(
        rock, EcsPerceptible{EntityKind::Object, "rock", 0.8f, false, true});
    key = world.create();
    world.emplace<EcsTransform>(key, EcsTransform{{0, 0, 5}, 0});
    world.emplace<EcsPerceptible>(
        key, EcsPerceptible{EntityKind::Item, "key", 0.2f, true, false});
  }
};

void test_snapshot() {
  Fixture f;
  EcsPerceptionSource src(f.world, f.agent, "room");
  auto scene = src.next_percept();
  CHECK(scene.has_value());
  CHECK(scene->validate().empty());
  CHECK(scene->entities.size() == 4);
  CHECK(scene->agent_entity == ecs_percept_id(f.agent));
  CHECK(scene->provenance.kind == SourceKind::Mock);
  CHECK(!scene->provenance.checkpoint_public);
  const EntityPercept* door = scene->find_entity(ecs_percept_id(f.door));
  CHECK(door != nullptr && door->kind == EntityKind::Door);
  CHECK(door->interactable && near(door->position.x, 3.0f));
  const EntityPercept* self = scene->find_entity(scene->agent_entity);
  CHECK(self != nullptr && self->kind == EntityKind::Agent);
  CHECK(!self->interactable);  // never targets itself
  // Invisible key is perceived as invisible, not nearest.
  const EntityPercept* key = scene->find_entity(ecs_percept_id(f.key));
  CHECK(key != nullptr && !key->visible);
  CHECK(scene->nearest_interactable() == door);
  // Percept id round-trips the generational handle.
  CHECK(ecs_entity_from_percept_id(ecs_percept_id(f.door)) == f.door);
  CHECK(ecs_entity_from_percept_id(0) == ecs::kNullEntity);
  // Empty scene id / stale agent refuse by name, no snapshot.
  EcsPerceptionSource bad(f.world, f.agent, "");
  CHECK(!bad.next_percept().has_value());
  CHECK(contains(bad.last_error(), "scene_id_empty"));
  ecs::Entity ghost = f.world.create();
  f.world.destroy(ghost);
  EcsPerceptionSource stale(f.world, ghost, "room");
  CHECK(!stale.next_percept().has_value());
  CHECK(contains(stale.last_error(), "agent_stale"));
  // Agent without Transform refuses.
  ecs::Entity bare = f.world.create();
  EcsPerceptionSource bare_src(f.world, bare, "room");
  CHECK(!bare_src.next_percept().has_value());
  CHECK(contains(bare_src.last_error(), "transform_missing"));
  // Registration is idempotent.
  CHECK(register_ecs_snapshot_components(f.world).empty());
}

void test_episode_move_interact() {
  Fixture f;
  MockAdnlAgent brain;
  InMemoryMemoryStore memory;
  EcsMockEpisodeConfig cfg;
  cfg.session.agent_id = "mock-agent";
  cfg.steps = 30;  // 0.2 m/step: 3 m door, reach at <=1.5 m
  EcsMockEpisodeResult r =
      run_ecs_mock_episode(f.world, f.agent, brain, memory, cfg);
  CHECK(r.ok());
  if (!r.ok()) std::printf("episode error: %s\n", r.error.c_str());
  CHECK(r.provenance.kind == SourceKind::Mock);
  CHECK(r.steps_run == 30);
  CHECK(r.actions.size() == 30);
  CHECK(r.actions.front().kind == ActionKind::MoveTo);
  CHECK(r.actions.front().target_entity == ecs_percept_id(f.door));
  // Transform really moved toward the door and stopped in reach.
  CHECK(r.final_agent_position.x > 1.4f);
  CHECK(r.final_agent_position.x <= 3.0f);
  CHECK(near(r.final_agent_position.z, 0.0f));
  CHECK(r.total_displacement_m > 1.4f);
  const EcsTransform* tf = f.world.get<EcsTransform>(f.agent);
  CHECK(tf != nullptr && near(tf->position.x, r.final_agent_position.x));
  CHECK(tf->yaw_deg > 80.0f && tf->yaw_deg < 100.0f);  // facing +x
  // Interact write-back stamped the door component.
  const EcsInteractState* st = f.world.get<EcsInteractState>(f.door);
  CHECK(st != nullptr && st->interacted);
  CHECK(st->interact_count >= 1);
  bool saw_interact = false;
  for (const auto& a : r.actions)
    if (a.kind == ActionKind::Interact) saw_interact = true;
  CHECK(saw_interact);
  // Trajectory hash chain intact; tamper/reorder detected.
  CHECK(r.trajectory_verify.empty());
  CHECK(TrajectoryLog::verify(r.trajectory.events()).empty());
  CHECK(r.trajectory.events().size() >= 61);  // system+2/step
  auto tampered = r.trajectory.events();
  tampered[3].summary = "forged";
  CHECK(TrajectoryLog::verify(tampered) == "hash_mismatch");
  auto reordered = r.trajectory.events();
  std::swap(reordered[1], reordered[2]);
  CHECK(!TrajectoryLog::verify(reordered).empty());
  // JSONL carries summaries only, no memory/checkpoint content.
  const std::string jsonl = r.trajectory.to_jsonl();
  CHECK(contains(jsonl, "\"kind\":\"percept\""));
  CHECK(contains(jsonl, "provenance=mock"));
  CHECK(!contains(jsonl, "checkpoint_id"));
}

void test_episode_speech_memory() {
  Fixture f;
  MockAdnlAgent brain;
  InMemoryMemoryStore memory;
  EcsMockEpisodeConfig cfg;
  cfg.session.agent_id = "mock-agent";
  cfg.steps = 3;
  PerceptEvent ev;
  ev.kind = PerceptEventKind::Speech;
  ev.source_entity = ecs_percept_id(f.rock);
  ev.text = "hello agent";
  ev.salience = 0.9f;
  cfg.initial_events = {ev};
  EcsMockEpisodeResult r =
      run_ecs_mock_episode(f.world, f.agent, brain, memory, cfg);
  CHECK(r.ok());
  CHECK(r.actions.front().kind == ActionKind::Speak);
  CHECK(r.memory_size == 1);  // episodic write, private
  auto hits = memory.read(MemoryQuery{"hello", std::nullopt, 4});
  CHECK(hits.size() == 1);
  CHECK(hits[0].visibility == MemoryVisibility::PrivateAgent);
  CHECK(hits[0].provenance.kind == SourceKind::Mock);
  const EcsSpeechOut* sp = f.world.get<EcsSpeechOut>(f.agent);
  CHECK(sp != nullptr && sp->speak_count == 1);
  CHECK(sp->last_text == "[mock] heard you");
  // Trajectory logs the write, never the memory text.
  CHECK(!contains(r.trajectory.to_jsonl(), "hello agent"));
}

void test_sink_refusals_no_mutation() {
  Fixture f;
  EcsPerceptionSource src(f.world, f.agent, "room");
  auto scene = src.next_percept();
  EcsActionSink sink(f.world, f.agent);
  // Interact out of reach: refused, door unstamped.
  ActionIntent a;
  a.kind = ActionKind::Interact;
  a.target_entity = ecs_percept_id(f.door);
  CHECK(contains(sink.submit(a, *scene), "interact_out_of_reach"));
  CHECK(f.world.get<EcsInteractState>(f.door) == nullptr);
  // Non-interactable target refused.
  a.target_entity = ecs_percept_id(f.rock);
  CHECK(contains(sink.submit(a, *scene), "not_interactable"));
  // Hallucinated target (not in scene) refused by validation.
  a.target_entity = 999999;
  CHECK(contains(sink.submit(a, *scene), "target_entity_not_in_scene"));
  // MoveTo cap: one step moves at most speed*dt = 0.2 m.
  ActionIntent mv;
  mv.kind = ActionKind::MoveTo;
  mv.target_position = {10, 0, 0};
  CHECK(sink.submit(mv, *scene).empty());
  CHECK(near(sink.last_displacement_m(), 0.2f));
  CHECK(near(f.world.get<EcsTransform>(f.agent)->position.x, 0.2f));
  // LookAt turns yaw without moving.
  ActionIntent look;
  look.kind = ActionKind::LookAt;
  look.target_position = {0.2f, 0, 5};
  CHECK(sink.submit(look, *scene).empty());
  CHECK(near(f.world.get<EcsTransform>(f.agent)->yaw_deg, 0.0f));
  CHECK(near(f.world.get<EcsTransform>(f.agent)->position.x, 0.2f));
}

struct NativeBrain final : IAdnlAgent {
  Provenance provenance() const override {
    return {SourceKind::Native, "", "", "x", false};
  }
  ActionIntent step(const ScenePercept&, IMemoryStore&) override {
    return {};
  }
};

void test_red_lines() {
  Fixture f;
  MockAdnlAgent brain;
  InMemoryMemoryStore memory;
  // Training on: refused before any step, world untouched.
  EcsMockEpisodeConfig cfg;
  cfg.session.agent_id = "mock-agent";
  cfg.session.training_enabled = true;
  EcsMockEpisodeResult r =
      run_ecs_mock_episode(f.world, f.agent, brain, memory, cfg);
  CHECK(!r.ok());
  CHECK(contains(r.error, "training_postponed"));
  CHECK(r.steps_run == 0);
  CHECK(near(f.world.get<EcsTransform>(f.agent)->position.x, 0.0f));
  cfg.session.training_enabled = false;
  cfg.session.personalized_training_enabled = true;
  r = run_ecs_mock_episode(f.world, f.agent, brain, memory, cfg);
  CHECK(!r.ok() && contains(r.error, "training_postponed"));
  // Non-Mock provenance: real brain NOT_CONNECTED, refused.
  cfg.session.personalized_training_enabled = false;
  NativeBrain native;
  r = run_ecs_mock_episode(f.world, f.agent, native, memory, cfg);
  CHECK(!r.ok());
  CHECK(contains(r.error, "provenance_not_mock"));
  CHECK(r.steps_run == 0);
  // Export gate: checkpoint/memory never public.
  CHECK(authorize_export(ExportPurpose::PublicRelease, true) ==
        "denied_checkpoint_memory_never_public");
  CHECK(authorize_export(ExportPurpose::ResearchShare, true) ==
        "denied_checkpoint_memory_never_public");
  CHECK(authorize_export(ExportPurpose::PrivateBackup, true).empty());
  CHECK(authorize_export(ExportPurpose::PublicRelease, false).empty());
  Provenance pub{SourceKind::Mock, "", "", "x", true};
  CHECK(pub.validate() == "checkpoint_must_never_be_public");
}
}  // namespace

int main() {
  test_snapshot();
  test_episode_move_interact();
  test_episode_speech_memory();
  test_sink_refusals_no_mutation();
  test_red_lines();
  std::printf(
      "adnl_ecs52 checks=%d failures=%d provenance=mock "
      "real_brain=NOT_CONNECTED carrier=0/4 template=0/7 "
      "READY=NONE real_gpu=NOT_VERIFIED formal_assets=0\n",
      g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
