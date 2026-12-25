#pragma once

// WEFTFORGE editor: headless script runner.
//
// Line-based operation scripts drive the same EditorApp operation API as
// mouse input, so automated verification exercises real editor paths.
// Tokens {work} and {source} in paths are substituted by the caller.
// Commands (one per line, '#' comments):
//   new_project <dir> <name...>      open_project <dir>
//   stage <abs_src> <relpath>        import <relpath>
//   create <name> [parent]           select <name>
//   rename <old> <new>               reparent <name> <parent|root>
//   transform <name> px py pz ex ey ez sx sy sz
//   material <name> r g b a metallic roughness
//   mesh <name> <relpath>            camera <name> fov near far
//   hide|show|lock|unlock <name>     delete <name>
//   undo | redo | save | reopen
//   orbit <dyaw> <dpitch> <wheel>    gizmo_mode <translate|rotate|scale>
//   gizmo_space <world|local>        gizmo <axis> <pixels>
//   viewport <w> <h>                 frames <n>
//   screenshot <path>                relocate <relpath>
//   assert_objects <n>               assert_dirty <0|1>
//   assert_selected <name>           assert_position <name> x y z
//   minimap_demo                     minimap_show <0|1>
//   minimap_focus <x> <z>            minimap_zoom <factor>
//   minimap_pan <dx> <dy>            assert_minimap_state <cx> <cz> <state>
//   assert_minimap_centers <n>
//   assert_minimap_actors <n>        assert_minimap_actor <player|selected> <x> <z>
//   assert_minimap_actor_near <player|selected> <x> <z> <tol>
//   minimap_click <x> <z>            minimap_teleport_cancel
//   minimap_drive <rounds>           assert_minimap_teleport <state>
//   assert_minimap_teleport_grade <grade>
//   assert_actor_body_at <player|selected> <x> <z> <tol>
//   physics_demo                     physics_drive <steps>
//   physics_panel_show <0|1>         physics_panel_tab <tab>
//   physics_overlay <0|1>            screenshot_hd <path>
//   assert_physics_bodies_at_least <n>
//   assert_physics_regions_at_least <n>
//   quit

#include <memory>
#include <string>

#include "weftforge/core/job_system.h"
#include "weftforge/core/result.h"
#include "weftforge/editor/editor_app.h"
#include "weftforge/physics/physics_world.h"
#include "weftforge/physics/teleport_adapter.h"
#include "weftforge/rhi/rhi.h"
#include "weftforge/world/heightfield_landing.h"
#include "weftforge/world/partition.h"
#include "weftforge/world/teleport_service.h"
#include "weftforge/world/world_instance.h"

namespace wf::editor {

class EditorScriptRunner {
 public:
  EditorScriptRunner(EditorApp& app, rhi::Device& device, std::string work_dir,
                     std::string source_dir)
      : app_(app), device_(device), work_dir_(std::move(work_dir)),
        source_dir_(std::move(source_dir)) {}
  ~EditorScriptRunner();

  // Executes one script line. Frame pumping is the caller's job except
  // for `frames`/`screenshot`, which need rendered frames: the caller
  // provides pump_frames via the callback set with set_frame_pump().
  Status execute_line(const std::string& line);
  Status execute_script(const std::string& script_text);

  void set_frame_pump(void (*pump)(void* context, int frames), void* context) {
    pump_ = pump;
    pump_context_ = context;
  }
  bool quit_requested() const { return quit_; }
  int assertions_passed() const { return assertions_; }

 private:
  std::string substitute(const std::string& token) const;
  ObjectId require_object(const std::string& name, Status& status) const;
  Status minimap_demo();
  Status minimap_drive(int rounds);
  Status physics_demo();
  Status physics_drive(int steps);

  EditorApp& app_;
  rhi::Device& device_;
  // Minimap demo world (minimap_demo command): a real partition
  // with real streaming states (including a genuinely Failed
  // chunk) attached read-only to the editor minimap.
  std::unique_ptr<JobSystem> demo_jobs_;
  std::unique_ptr<world::IChunkContentSource> demo_source_;
  std::unique_ptr<world::WorldPartition> demo_partition_;
  std::unique_ptr<world::WorldInstance> demo_instance_;
  // Phase C/D demo wiring: live TeleportService with the physics
  // adapter (WORLD D) and GroundOnly+physics-screening landing
  // provider, driven by minimap_drive rounds.
  std::unique_ptr<world::TeleportService> demo_service_;
  std::unique_ptr<physics::PhysicsWorld> demo_physics_;
  std::unique_ptr<physics::PhysicsTeleportAdapter> demo_adapter_;
  std::unique_ptr<world::HeightfieldLandingProvider> demo_ground_;
  std::unique_ptr<physics::PhysicsLandingProvider> demo_provider_;
  // Physics Observatory demo world (physics_demo command,
  // WF-M5-009 P2): real partition + Full-level PhysicsWorld with
  // a tower, cross-region stack, budget deferrals, a velocity
  // clamp anomaly, cooks of several kinds, and a real save.
  std::unique_ptr<JobSystem> phys_jobs_;
  std::unique_ptr<world::IChunkContentSource> phys_source_;
  std::unique_ptr<world::WorldPartition> phys_partition_;
  std::unique_ptr<world::WorldInstance> phys_instance_;
  std::unique_ptr<physics::PhysicsWorld> phys_physics_;
  std::string work_dir_;
  std::string source_dir_;
  void (*pump_)(void*, int) = nullptr;
  void* pump_context_ = nullptr;
  bool quit_ = false;
  int assertions_ = 0;
};

}  // namespace wf::editor
