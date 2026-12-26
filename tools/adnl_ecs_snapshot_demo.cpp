// Shuttleforge ADNL ECS perception snapshot demo
// (fifty-second cut, 2026-12-26): builds a real
// wf::ecs::World (agent / door / rock / key entities with
// Transform+Perceptible components), snapshots it into a
// ScenePercept, feeds the MockAdnlAgent (provenance=Mock --
// NOT a real brain, real brain NOT_CONNECTED), writes each
// ActionIntent back into ECS (MoveTo moves the agent
// Transform toward the door, Interact stamps the door's
// interact state, an opening Speech event yields a Speak
// intent + private episodic memory write), and verifies the
// hash-chained trajectory log. Red lines printed, not just
// asserted: checkpoint/memory export denied for public
// release, training refused. Trajectory summaries only --
// no memory text, no checkpoint content.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/adnl_ecs_snapshot_demo.cpp
//   -o /tmp/adnl_ecs_snapshot_demo
#include <cstdio>
#include <string>

#include "weftforge/runtime/adnl_ecs_snapshot.h"

using namespace wf::adnl;
namespace ecs = wf::ecs;

int main() {
  ecs::World world;
  if (std::string e = register_ecs_snapshot_components(world);
      !e.empty()) {
    std::fprintf(stderr, "ADNL_ECS_SNAPSHOT_DEMO_FAILED:%s\n", e.c_str());
    return 2;
  }
  auto spawn = [&world](Vec3 pos, EntityKind kind, const char* label,
                        float radius, bool interactable, bool visible) {
    ecs::Entity e = world.create();
    world.emplace<EcsTransform>(e, EcsTransform{pos, 0.0f});
    world.emplace<EcsPerceptible>(
        e, EcsPerceptible{kind, label, radius, interactable, visible});
    return e;
  };
  ecs::Entity agent = spawn({0, 0, 0}, EntityKind::Agent, "agent", 0.4f,
                            false, true);
  ecs::Entity door = spawn({3, 0, 0}, EntityKind::Door, "door", 0.5f,
                           true, true);
  spawn({-2, 0, 1}, EntityKind::Object, "rock", 0.8f, false, true);
  spawn({0, 0, 5}, EntityKind::Item, "key", 0.2f, true, false);
  std::printf(
      "ADNL_ECS_SNAPSHOT_DEMO world_entities=%zu components=%zu "
      "provenance=mock real_brain=NOT_CONNECTED\n",
      world.alive_count(), world.component_count());

  MockAdnlAgent brain;
  InMemoryMemoryStore memory;
  EcsMockEpisodeConfig cfg;
  cfg.scene_id = "ecs_snapshot_demo_room";
  cfg.session.agent_id = "mock-agent";
  cfg.steps = 30;
  PerceptEvent hello;
  hello.kind = PerceptEventKind::Speech;
  hello.text = "hello agent";
  hello.salience = 0.9f;
  cfg.initial_events = {hello};

  EcsMockEpisodeResult r =
      run_ecs_mock_episode(world, agent, brain, memory, cfg);
  if (!r.ok()) {
    std::fprintf(stderr, "ADNL_ECS_SNAPSHOT_DEMO_FAILED:%s\n",
                 r.error.c_str());
    return 2;
  }
  int move_to = 0, interact = 0, speak = 0, wait = 0;
  for (const ActionIntent& a : r.actions) {
    switch (a.kind) {
      case ActionKind::MoveTo: ++move_to; break;
      case ActionKind::Interact: ++interact; break;
      case ActionKind::Speak: ++speak; break;
      case ActionKind::Wait: ++wait; break;
      default: break;
    }
  }
  const EcsInteractState* door_state =
      world.get<EcsInteractState>(door);
  const EcsSpeechOut* speech = world.get<EcsSpeechOut>(agent);
  std::printf(
      "ADNL_ECS_SNAPSHOT_DEMO steps=%llu actions move_to=%d "
      "interact=%d speak=%d wait=%d final_agent=(%.3f,%.3f,%.3f) "
      "total_displacement_m=%.3f door_interacted=%s "
      "door_interact_count=%llu speak_count=%llu memory_records=%zu "
      "memory_visibility=private_agent\n",
      static_cast<unsigned long long>(r.steps_run), move_to, interact,
      speak, wait, r.final_agent_position.x, r.final_agent_position.y,
      r.final_agent_position.z, r.total_displacement_m,
      door_state && door_state->interacted ? "true" : "false",
      static_cast<unsigned long long>(
          door_state ? door_state->interact_count : 0),
      static_cast<unsigned long long>(speech ? speech->speak_count : 0),
      r.memory_size);
  std::printf(
      "ADNL_ECS_SNAPSHOT_DEMO trajectory_events=%zu "
      "trajectory_verify=%s last_hash=%llu\n",
      r.trajectory.events().size(),
      r.trajectory_verify.empty() ? "intact" : r.trajectory_verify.c_str(),
      static_cast<unsigned long long>(
          r.trajectory.events().empty()
              ? 0
              : r.trajectory.events().back().hash));
  // Red-line probes, printed as measured refusals.
  EcsMockEpisodeConfig train_cfg = cfg;
  train_cfg.session.training_enabled = true;
  InMemoryMemoryStore mem2;
  EcsMockEpisodeResult refused =
      run_ecs_mock_episode(world, agent, brain, mem2, train_cfg);
  std::printf(
      "ADNL_ECS_SNAPSHOT_DEMO red_lines "
      "public_export_checkpoint_memory=%s "
      "research_share_checkpoint_memory=%s training=%s "
      "provenance=%s checkpoint_public=false\n",
      authorize_export(ExportPurpose::PublicRelease, true).c_str(),
      authorize_export(ExportPurpose::ResearchShare, true).c_str(),
      refused.error.c_str(), source_kind_name(r.provenance.kind));
  std::printf(
      "ADNL_ECS_SNAPSHOT_DEMO_OK carrier=0/4 template=0/7 "
      "READY=NONE real_gpu=NOT_VERIFIED formal_assets=0 "
      "pathfinding=NOT_VERIFIED\n");
  return 0;
}
