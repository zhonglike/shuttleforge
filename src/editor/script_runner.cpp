#include "weftforge/editor/script_runner.h"

#include <cmath>
#include <sstream>

#include "weftforge/assets/image_io.h"
#include "weftforge/core/filesystem.h"
#include "weftforge/physics/physics_save.h"

namespace wf::editor {
namespace {

// Demo chunk source: procedural everywhere except one chunk that
// genuinely fails to load, so the minimap shows a real Failed
// state produced by the real streaming pipeline.
class MinimapDemoSource final : public world::IChunkContentSource {
 public:
  wf::Result<world::ChunkContent> load(world::ChunkCoord coord) override {
    if (coord == world::ChunkCoord{2, 0}) {
      return wf::make_error(wf::ErrorCode::Unavailable, "demo chunk failure");
    }
    return inner_.load(coord);
  }

 private:
  world::ProceduralChunkSource inner_{11};
};

std::vector<std::string> split_tokens(const std::string& line) {
  std::vector<std::string> tokens;
  std::istringstream stream(line);
  std::string token;
  while (stream >> token) {
    tokens.push_back(token);
  }
  return tokens;
}

bool parse_number(const std::string& token, float& out) {
  char* end = nullptr;
  out = std::strtof(token.c_str(), &end);
  return end != token.c_str() && *end == '\0' && std::isfinite(out);
}

Status bad_args(const std::string& command) {
  return make_error(ErrorCode::InvalidArgument, "script: bad arguments for '" + command + "'");
}

}  // namespace

std::string EditorScriptRunner::substitute(const std::string& token) const {
  std::string out = token;
  const auto replace = [&out](const std::string& marker, const std::string& value) {
    std::size_t pos = 0;
    while ((pos = out.find(marker, pos)) != std::string::npos) {
      out.replace(pos, marker.size(), value);
      pos += value.size();
    }
  };
  replace("{work}", work_dir_);
  replace("{source}", source_dir_);
  return out;
}

EditorScriptRunner::~EditorScriptRunner() {
  // Detach before the demo worlds die so the app never holds a
  // dangling partition/service/physics pointer.
  if (phys_physics_ != nullptr) {
    app_.detach_physics_world();
  }
  if (demo_partition_ != nullptr) {
    app_.attach_minimap_teleport_service(nullptr);
    app_.attach_minimap_partition(nullptr);
    app_.attach_minimap_instance(nullptr);
  }
  if (demo_service_ != nullptr) demo_service_->shutdown();
}

Status EditorScriptRunner::minimap_demo() {
  demo_jobs_ = std::make_unique<JobSystem>(2);
  demo_jobs_->start();
  demo_source_ = std::make_unique<MinimapDemoSource>();
  world::PartitionConfig config;
  config.max_loaded_chunks = 100000;
  config.max_bytes = 1ull << 30;
  demo_partition_ =
      std::make_unique<world::WorldPartition>(*demo_jobs_, *demo_source_, config);
  demo_instance_ = world::WorldInstance::create("minimap-demo", 42);
  auto player = demo_instance_->create_object(world::WorldPosition{250.0, 0.0, 250.0});
  if (!player.ok()) return player.error();
  auto selected =
      demo_instance_->create_object(world::WorldPosition{750.0, 0.0, 750.0});
  if (!selected.ok()) return selected.error();

  world::LoadCenter player_center;
  player_center.id = 1;
  player_center.kind = world::LoadCenterKind::Player;
  player_center.position = world::WorldPosition{250.0, 0.0, 250.0};
  player_center.radius_m = 1200.0;
  demo_partition_->upsert_load_center(player_center);
  world::LoadCenter camera_center;
  camera_center.id = 2;
  camera_center.kind = world::LoadCenterKind::Camera;
  camera_center.position = world::WorldPosition{2250.0, 0.0, 750.0};
  camera_center.radius_m = 800.0;
  demo_partition_->upsert_load_center(camera_center);
  world::LoadCenter story_center;
  story_center.id = 3;
  story_center.kind = world::LoadCenterKind::Story;
  story_center.position = world::WorldPosition{-1750.0, 0.0, -250.0};
  story_center.radius_m = 600.0;
  demo_partition_->upsert_load_center(story_center);

  // Drive streaming to quiescence with bounded waits (the Failed
  // demo chunk exhausts its retries and stays Failed).
  for (int round = 0; round < 60; ++round) {
    demo_partition_->update();
    if (!demo_jobs_->wait_idle(30.0)) {
      return make_error(ErrorCode::Timeout, "minimap_demo: streaming did not settle");
    }
    demo_partition_->poll_completions();
    if (demo_partition_->stats().loading == 0) break;
  }
  if (demo_partition_->stats().loading != 0) {
    return make_error(ErrorCode::Timeout, "minimap_demo: streaming did not settle");
  }
  // Phase C/D wiring: live TeleportService + PhysicsWorld with
  // bodies for both actors, the WORLD D physics adapter, and a
  // GroundOnly heightfield provider composed with physics
  // bounds screening. The player center (id 1) is bound so it
  // migrates at commit.
  auto service = world::TeleportService::create(*demo_instance_, *demo_partition_);
  if (!service.ok()) return service.error();
  demo_service_ = std::move(service.value());
  auto physics = physics::PhysicsWorld::create(physics::PhysicsWorldConfig{});
  if (!physics.ok()) return physics.error();
  demo_physics_ = std::move(physics.value());
  physics::ShapeDesc capsule;
  capsule.kind = physics::ShapeKind::Capsule;
  capsule.radius = 0.35f;
  capsule.half_height = 0.55f;
  auto capsule_shape = demo_physics_->request_shape(capsule);
  if (!capsule_shape.ok()) return capsule_shape.error();
  physics::ShapeDesc box;
  box.kind = physics::ShapeKind::Box;
  box.half_extents = Vec3{0.5f, 0.5f, 0.5f};
  auto box_shape = demo_physics_->request_shape(box);
  if (!box_shape.ok()) return box_shape.error();
  physics::BodyDesc player_body;
  player_body.id = player.value();
  player_body.type = physics::BodyType::Kinematic;
  player_body.character = true;
  player_body.position = world::WorldPosition{250.0, 0.9, 250.0};
  player_body.shape = capsule_shape.value();
  player_body.collider_half_extents = Vec3{0.35f, 0.9f, 0.35f};
  if (Status status = demo_physics_->register_body(player_body); !status) {
    return status;
  }
  physics::BodyDesc selected_body;
  selected_body.id = selected.value();
  selected_body.type = physics::BodyType::Dynamic;
  selected_body.position = world::WorldPosition{750.0, 0.5, 750.0};
  selected_body.shape = box_shape.value();
  selected_body.collider_half_extents = Vec3{0.5f, 0.5f, 0.5f};
  if (Status status = demo_physics_->register_body(selected_body); !status) {
    return status;
  }
  demo_adapter_ = std::make_unique<physics::PhysicsTeleportAdapter>(*demo_physics_);
  demo_ground_ =
      std::make_unique<world::HeightfieldLandingProvider>(*demo_partition_);
  demo_provider_ =
      std::make_unique<physics::PhysicsLandingProvider>(*demo_physics_,
                                                        demo_ground_.get());
  demo_service_->set_physics_adapter(demo_adapter_.get());
  demo_service_->set_landing_provider(demo_provider_.get());
  if (Status status = demo_service_->bind_actor_center(player.value(), 1);
      !status) {
    return status;
  }

  app_.attach_minimap_partition(demo_partition_.get());
  app_.attach_minimap_instance(demo_instance_.get());
  app_.attach_minimap_teleport_service(demo_service_.get());
  app_.set_minimap_player_actor(player.value());
  app_.set_minimap_selected_actor(selected.value());
  app_.set_minimap_visible(true);
  app_.minimap_view().set_center(world::WorldPosition{250.0, 0.0, 250.0});
  app_.minimap_view().pixels_per_meter = 0.05;
  return minimap_drive(1);
}

Status EditorScriptRunner::minimap_drive(int rounds) {
  if (demo_partition_ == nullptr || demo_service_ == nullptr) {
    return make_error(ErrorCode::NotInitialized,
                      "minimap_drive: minimap_demo has not run");
  }
  for (int round = 0; round < rounds; ++round) {
    demo_partition_->update();
    if (!demo_jobs_->wait_idle(30.0)) {
      return make_error(ErrorCode::Timeout, "minimap_drive: jobs did not idle");
    }
    demo_partition_->poll_completions();
    demo_partition_->update();
    demo_instance_->time().advance(0.1);
    demo_service_->update();
    // WF-M5-007 P1: sync derives terrain statics and restores
    // captured state itself; failures surface by name instead
    // of being papered over by a manual static-ready assertion.
    auto sync_report = demo_physics_->sync_regions(*demo_partition_);
    if (!sync_report) return sync_report.error();
    if (!sync_report.value().failures.empty()) {
      return sync_report.value().failures.front().error;
    }
    demo_physics_->step_once();
  }
  app_.minimap_teleport().refresh_status();
  return ok_status();
}

Status EditorScriptRunner::physics_demo() {
  phys_jobs_ = std::make_unique<JobSystem>(2);
  phys_jobs_->start();
  phys_source_ = std::make_unique<world::ProceduralChunkSource>(7);
  world::PartitionConfig config;
  config.max_loaded_chunks = 100000;
  config.max_bytes = 1ull << 30;
  phys_partition_ =
      std::make_unique<world::WorldPartition>(*phys_jobs_, *phys_source_, config);
  phys_instance_ = world::WorldInstance::create("physics-demo", 7);
  world::LoadCenter center;
  center.id = 1;
  center.kind = world::LoadCenterKind::Player;
  center.position = world::WorldPosition{250.0, 0.0, 250.0};
  center.radius_m = 900.0;
  phys_partition_->upsert_load_center(center);
  for (int round = 0; round < 60; ++round) {
    phys_partition_->update();
    if (!phys_jobs_->wait_idle(30.0)) {
      return make_error(ErrorCode::Timeout, "physics_demo: streaming did not settle");
    }
    phys_partition_->poll_completions();
    if (phys_partition_->stats().loading == 0) break;
  }
  if (phys_partition_->stats().loading != 0) {
    return make_error(ErrorCode::Timeout, "physics_demo: streaming did not settle");
  }

  physics::PhysicsWorldConfig physics_config;
  physics_config.observatory_level = physics::ObservatoryLevel::Full;
  auto created = physics::PhysicsWorld::create(physics_config);
  if (!created.ok()) return created.error();
  phys_physics_ = std::move(created.value());

  const auto shape = [this](const physics::ShapeDesc& desc) -> Result<physics::ShapeHandle> {
    auto handle = phys_physics_->request_shape(desc);
    if (!handle.ok()) return handle.error();
    auto ready = phys_physics_->wait_shape_ready(handle.value(), 30.0);
    if (!ready.ok()) return ready.error();
    return handle.value();
  };
  physics::ShapeDesc plane_desc;
  plane_desc.kind = physics::ShapeKind::Plane;
  plane_desc.plane_normal = Vec3{0.0f, 1.0f, 0.0f};
  auto plane = shape(plane_desc);
  if (!plane.ok()) return plane.error();
  physics::ShapeDesc box_desc;
  box_desc.kind = physics::ShapeKind::Box;
  box_desc.half_extents = Vec3{0.5f, 0.5f, 0.5f};
  auto box = shape(box_desc);
  if (!box.ok()) return box.error();
  physics::ShapeDesc sphere_desc;
  sphere_desc.kind = physics::ShapeKind::Sphere;
  sphere_desc.radius = 0.4f;
  auto sphere = shape(sphere_desc);
  if (!sphere.ok()) return sphere.error();
  physics::ShapeDesc capsule_desc;
  capsule_desc.kind = physics::ShapeKind::Capsule;
  capsule_desc.radius = 0.35f;
  capsule_desc.half_height = 0.55f;
  auto capsule = shape(capsule_desc);
  if (!capsule.ok()) return capsule.error();

  std::uint64_t counter = 1;
  const auto add = [this, &counter](physics::BodyType type, world::WorldPosition position,
                                    physics::ShapeHandle handle, Vec3 half,
                                    Vec3 velocity = Vec3{}, bool character = false) -> Status {
    physics::BodyDesc desc;
    desc.id = physics::BodyId{77, counter++};
    desc.type = type;
    desc.position = position;
    desc.shape = handle;
    desc.collider_half_extents = half;
    desc.linear_velocity = velocity;
    desc.character = character;
    return phys_physics_->register_body(desc);
  };
  if (Status status = add(physics::BodyType::Static, {250.0, 0.0, 250.0}, plane.value(),
                          Vec3{300.0f, 1.0f, 300.0f});
      !status) {
    return status;
  }
  for (int i = 0; i < 10; ++i) {
    if (Status status = add(physics::BodyType::Dynamic, {100.0, 0.5 + i * 1.0, 250.0},
                            box.value(), Vec3{0.5f, 0.5f, 0.5f});
        !status) {
      return status;
    }
  }
  for (int i = 0; i < 6; ++i) {
    if (Status status = add(physics::BodyType::Dynamic, {499.6, 0.5 + i * 1.0, 250.0},
                            box.value(), Vec3{0.5f, 0.5f, 0.5f});
        !status) {
      return status;
    }
    if (Status status = add(physics::BodyType::Dynamic, {500.7, 0.5 + i * 1.0, 250.0},
                            box.value(), Vec3{0.5f, 0.5f, 0.5f});
        !status) {
      return status;
    }
  }
  // Fast sphere: exceeds the solver velocity cap -> real
  // VelocityClamp anomaly events for the browser.
  if (Status status = add(physics::BodyType::Dynamic, {150.0, 3.0, 250.0}, sphere.value(),
                          Vec3{0.4f, 0.4f, 0.4f}, Vec3{500.0f, 0.0f, 0.0f});
      !status) {
    return status;
  }
  if (Status status = add(physics::BodyType::Kinematic, {250.0, 0.9, 250.0}, capsule.value(),
                          Vec3{0.35f, 0.9f, 0.35f}, Vec3{}, true);
      !status) {
    return status;
  }

  // Region budget of 2 first: the partition demands more chunks
  // than the budget admits, producing real deferral records;
  // then the budget lifts and the regions activate with waits.
  physics::RegionBudgetConfig budget;
  budget.max_active_regions = 2;
  if (Status status = phys_physics_->set_region_budget(budget); !status) return status;
  if (Status status = physics_drive(30); !status) return status;
  budget.max_active_regions = 0;
  if (Status status = phys_physics_->set_region_budget(budget); !status) return status;
  if (Status status = physics_drive(240); !status) return status;

  // Real save so the Persistence tab has measured data.
  const std::string save_dir = fs::join_path(work_dir_, "physics_demo_save");
  std::vector<world::ChunkCoord> resident;
  for (world::ChunkCoord coord : phys_physics_->active_regions()) resident.push_back(coord);
  auto saved = physics::save_world_and_physics(*phys_instance_, *phys_physics_, save_dir,
                                               resident);
  if (!saved.ok()) return saved.error();

  app_.attach_physics_world(phys_physics_.get());
  app_.physics_panel().publish_debug_frame();
  app_.physics_panel().refresh_now();
  app_.set_physics_panel_visible(true);
  return ok_status();
}

Status EditorScriptRunner::physics_drive(int steps) {
  if (phys_partition_ == nullptr || phys_physics_ == nullptr) {
    return make_error(ErrorCode::NotInitialized, "physics_drive: physics_demo has not run");
  }
  for (int i = 0; i < steps; ++i) {
    phys_partition_->update();
    if (!phys_jobs_->wait_idle(30.0)) {
      return make_error(ErrorCode::Timeout, "physics_drive: jobs did not idle");
    }
    phys_partition_->poll_completions();
    auto sync_report = phys_physics_->sync_regions(*phys_partition_);
    if (!sync_report) return sync_report.error();
    phys_physics_->step_once();
  }
  if (app_.physics_panel().attached()) {
    app_.physics_panel().publish_debug_frame();
    app_.physics_panel().refresh_now();
  }
  return ok_status();
}

ObjectId EditorScriptRunner::require_object(const std::string& name, Status& status) const {
  const ObjectId id = app_.find_by_name(name);
  if (!id.valid()) {
    status = make_error(ErrorCode::NotFound, "script: object not found: " + name);
  }
  return id;
}

Status EditorScriptRunner::execute_script(const std::string& script_text) {
  std::istringstream stream(script_text);
  std::string line;
  int line_number = 0;
  while (std::getline(stream, line)) {
    line_number += 1;
    if (Status status = execute_line(line); !status.ok()) {
      return make_error(status.error().code,
                        "script line " + std::to_string(line_number) + ": " +
                            status.error().message);
    }
    if (quit_) {
      break;
    }
  }
  return ok_status();
}

Status EditorScriptRunner::execute_line(const std::string& line) {
  const std::vector<std::string> raw = split_tokens(line);
  if (raw.empty() || raw[0].rfind('#', 0) == 0) {
    return ok_status();
  }
  std::vector<std::string> tok;
  tok.reserve(raw.size());
  for (const std::string& token : raw) {
    tok.push_back(substitute(token));
  }
  const std::string& cmd = tok[0];
  Status status;

  if (cmd == "quit") {
    quit_ = true;
    return ok_status();
  }
  if (cmd == "new_project") {
    if (tok.size() < 3) return bad_args(cmd);
    std::string name = tok[2];
    for (std::size_t i = 3; i < tok.size(); ++i) name += " " + tok[i];
    return app_.new_project(tok[1], name);
  }
  if (cmd == "open_project") {
    if (tok.size() != 2) return bad_args(cmd);
    return app_.open_project(tok[1]);
  }
  if (cmd == "stage") {
    if (tok.size() != 3) return bad_args(cmd);
    auto bytes = fs::read_binary_file(tok[1]);
    if (!bytes.ok()) return bytes.error();
    return fs::write_binary_file_atomic(fs::join_path(app_.project_root(), tok[2]), bytes.value());
  }
  if (cmd == "import") {
    if (tok.size() != 2) return bad_args(cmd);
    auto id = app_.import_asset(tok[1]);
    return id.ok() ? ok_status() : Status(id.error());
  }
  if (cmd == "create") {
    if (tok.size() < 2 || tok.size() > 3) return bad_args(cmd);
    ObjectId parent = kInvalidObjectId;
    if (tok.size() == 3) {
      parent = require_object(tok[2], status);
      if (!status.ok()) return status;
    }
    auto id = app_.create_object(tok[1], parent);
    return id.ok() ? ok_status() : Status(id.error());
  }
  if (cmd == "select") {
    if (tok.size() != 2) return bad_args(cmd);
    const ObjectId id = require_object(tok[1], status);
    if (!status.ok()) return status;
    app_.select(id, false);
    return ok_status();
  }
  if (cmd == "rename") {
    if (tok.size() != 3) return bad_args(cmd);
    const ObjectId id = require_object(tok[1], status);
    if (!status.ok()) return status;
    return app_.rename_object(id, tok[2]);
  }
  if (cmd == "reparent") {
    if (tok.size() != 3) return bad_args(cmd);
    const ObjectId id = require_object(tok[1], status);
    if (!status.ok()) return status;
    ObjectId parent = kInvalidObjectId;
    if (tok[2] != "root") {
      parent = require_object(tok[2], status);
      if (!status.ok()) return status;
    }
    return app_.reparent_object(id, parent);
  }
  if (cmd == "transform") {
    if (tok.size() != 11) return bad_args(cmd);
    const ObjectId id = require_object(tok[1], status);
    if (!status.ok()) return status;
    float v[9];
    for (int i = 0; i < 9; ++i) {
      if (!parse_number(tok[2 + i], v[i])) return bad_args(cmd);
    }
    Transform transform;
    transform.position = {v[0], v[1], v[2]};
    const Quat qx = Quat::from_axis_angle({1, 0, 0}, radians(v[3]));
    const Quat qy = Quat::from_axis_angle({0, 1, 0}, radians(v[4]));
    const Quat qz = Quat::from_axis_angle({0, 0, 1}, radians(v[5]));
    transform.rotation = (qx * qy * qz).normalized();
    transform.scale = {v[6], v[7], v[8]};
    return app_.set_transform(id, transform);
  }
  if (cmd == "material") {
    if (tok.size() != 8) return bad_args(cmd);
    const ObjectId id = require_object(tok[1], status);
    if (!status.ok()) return status;
    float v[6];
    for (int i = 0; i < 6; ++i) {
      if (!parse_number(tok[2 + i], v[i])) return bad_args(cmd);
    }
    Components components = app_.document().find(id)->components;
    if (!components.material.has_value()) {
      components.material = MaterialComponent{};
    }
    components.material->base_color = {v[0], v[1], v[2], v[3]};
    components.material->metallic = v[4];
    components.material->roughness = v[5];
    return app_.set_components(id, components);
  }
  if (cmd == "mesh") {
    if (tok.size() != 3) return bad_args(cmd);
    const ObjectId id = require_object(tok[1], status);
    if (!status.ok()) return status;
    auto asset = app_.import_asset(tok[2]);
    if (!asset.ok()) return asset.error();
    Components components = app_.document().find(id)->components;
    components.mesh = MeshComponent{asset.value()};
    return app_.set_components(id, components);
  }
  if (cmd == "camera") {
    if (tok.size() != 5) return bad_args(cmd);
    const ObjectId id = require_object(tok[1], status);
    if (!status.ok()) return status;
    float fov = 0, near_plane = 0, far_plane = 0;
    if (!parse_number(tok[2], fov) || !parse_number(tok[3], near_plane) ||
        !parse_number(tok[4], far_plane)) {
      return bad_args(cmd);
    }
    Components components = app_.document().find(id)->components;
    components.camera = CameraComponent{fov, near_plane, far_plane};
    return app_.set_components(id, components);
  }
  if (cmd == "hide" || cmd == "show" || cmd == "lock" || cmd == "unlock") {
    if (tok.size() != 2) return bad_args(cmd);
    const ObjectId id = require_object(tok[1], status);
    if (!status.ok()) return status;
    const SceneObject* object = app_.document().find(id);
    bool hidden = object->hidden;
    bool locked = object->locked;
    if (cmd == "hide") hidden = true;
    if (cmd == "show") hidden = false;
    if (cmd == "lock") locked = true;
    if (cmd == "unlock") locked = false;
    return app_.set_visibility(id, hidden, locked);
  }
  if (cmd == "delete") {
    if (tok.size() != 2) return bad_args(cmd);
    const ObjectId id = require_object(tok[1], status);
    if (!status.ok()) return status;
    return app_.delete_object(id);
  }
  if (cmd == "undo") return app_.undo();
  if (cmd == "redo") return app_.redo();
  if (cmd == "save") return app_.save_project();
  if (cmd == "reopen") return app_.open_project(app_.project_root());
  if (cmd == "orbit") {
    if (tok.size() != 4) return bad_args(cmd);
    float dyaw = 0, dpitch = 0, wheel = 0;
    if (!parse_number(tok[1], dyaw) || !parse_number(tok[2], dpitch) ||
        !parse_number(tok[3], wheel)) {
      return bad_args(cmd);
    }
    app_.orbit_camera(dyaw, dpitch, wheel);
    return ok_status();
  }
  if (cmd == "gizmo_mode") {
    if (tok.size() != 2) return bad_args(cmd);
    if (tok[1] == "translate") app_.set_gizmo_mode(GizmoMode::Translate);
    else if (tok[1] == "rotate") app_.set_gizmo_mode(GizmoMode::Rotate);
    else if (tok[1] == "scale") app_.set_gizmo_mode(GizmoMode::Scale);
    else return bad_args(cmd);
    return ok_status();
  }
  if (cmd == "gizmo_space") {
    if (tok.size() != 2) return bad_args(cmd);
    if (tok[1] == "world") app_.set_gizmo_space(GizmoSpace::World);
    else if (tok[1] == "local") app_.set_gizmo_space(GizmoSpace::Local);
    else return bad_args(cmd);
    return ok_status();
  }
  if (cmd == "gizmo") {
    if (tok.size() != 3) return bad_args(cmd);
    float pixels = 0;
    if (!parse_number(tok[2], pixels)) return bad_args(cmd);
    return app_.gizmo_drag(std::atoi(tok[1].c_str()), pixels);
  }
  if (cmd == "viewport") {
    if (tok.size() != 3) return bad_args(cmd);
    app_.set_viewport_size(static_cast<std::uint32_t>(std::atoi(tok[1].c_str())),
                           static_cast<std::uint32_t>(std::atoi(tok[2].c_str())));
    return ok_status();
  }
  if (cmd == "frames") {
    if (tok.size() != 2 || pump_ == nullptr) return bad_args(cmd);
    pump_(pump_context_, std::atoi(tok[1].c_str()));
    return ok_status();
  }
  if (cmd == "screenshot") {
    if (tok.size() != 2) return bad_args(cmd);
    if (pump_ != nullptr) pump_(pump_context_, 2);
    auto image = app_.screenshot(device_, 1280, 720);
    if (!image.ok()) return image.error();
    return write_png(tok[1], image.value());
  }
  if (cmd == "screenshot_hd") {
    if (tok.size() != 2) return bad_args(cmd);
    if (pump_ != nullptr) pump_(pump_context_, 2);
    auto image = app_.screenshot(device_, 1920, 1080);
    if (!image.ok()) return image.error();
    return write_png(tok[1], image.value());
  }
  if (cmd == "physics_demo") {
    if (tok.size() != 1) return bad_args(cmd);
    return physics_demo();
  }
  if (cmd == "physics_drive") {
    if (tok.size() != 2) return bad_args(cmd);
    return physics_drive(std::atoi(tok[1].c_str()));
  }
  if (cmd == "physics_panel_show") {
    if (tok.size() != 2) return bad_args(cmd);
    app_.set_physics_panel_visible(tok[1] == "1");
    return ok_status();
  }
  if (cmd == "physics_panel_tab") {
    if (tok.size() != 2) return bad_args(cmd);
    const std::string& name = tok[1];
    PhysicsPanelTab tab;
    if (name == "overview") tab = PhysicsPanelTab::Overview;
    else if (name == "stages") tab = PhysicsPanelTab::Stages;
    else if (name == "contacts") tab = PhysicsPanelTab::ContactsIslands;
    else if (name == "history") tab = PhysicsPanelTab::History;
    else if (name == "memory") tab = PhysicsPanelTab::Memory;
    else if (name == "cook") tab = PhysicsPanelTab::Cook;
    else if (name == "regions") tab = PhysicsPanelTab::Regions;
    else if (name == "persistence") tab = PhysicsPanelTab::Persistence;
    else if (name == "anomalies") tab = PhysicsPanelTab::Anomalies;
    else if (name == "debug") tab = PhysicsPanelTab::DebugView;
    else return bad_args(cmd);
    app_.physics_panel().set_tab(tab);
    return ok_status();
  }
  if (cmd == "physics_overlay") {
    if (tok.size() != 2) return bad_args(cmd);
    app_.physics_panel().viz().viewport_overlay = tok[1] == "1";
    return ok_status();
  }
  if (cmd == "assert_physics_bodies_at_least") {
    if (tok.size() != 2) return bad_args(cmd);
    const physics::PhysicsSnapshot* snap = app_.physics_panel().snapshot();
    if (snap == nullptr) {
      return make_error(ErrorCode::Internal, "assert_physics_bodies_at_least: no snapshot");
    }
    if (static_cast<int>(snap->current.bodies_total) < std::atoi(tok[1].c_str())) {
      return make_error(ErrorCode::Internal,
                        "assert_physics_bodies_at_least: expected >= " + tok[1] + ", got " +
                            std::to_string(snap->current.bodies_total));
    }
    assertions_ += 1;
    return ok_status();
  }
  if (cmd == "assert_physics_regions_at_least") {
    if (tok.size() != 2) return bad_args(cmd);
    const physics::PhysicsSnapshot* snap = app_.physics_panel().snapshot();
    if (snap == nullptr) {
      return make_error(ErrorCode::Internal, "assert_physics_regions_at_least: no snapshot");
    }
    if (static_cast<int>(snap->regions.regions_present) < std::atoi(tok[1].c_str())) {
      return make_error(ErrorCode::Internal,
                        "assert_physics_regions_at_least: expected >= " + tok[1] + ", got " +
                            std::to_string(snap->regions.regions_present));
    }
    assertions_ += 1;
    return ok_status();
  }
  if (cmd == "relocate") {
    if (tok.size() != 2) return bad_args(cmd);
    for (const auto& [id, record] : app_.manifest().records()) {
      if (record.relative_path == tok[1]) {
        return app_.relocate_asset(id);
      }
    }
    return make_error(ErrorCode::NotFound, "script: no manifest record for " + tok[1]);
  }
  if (cmd == "assert_objects") {
    if (tok.size() != 2) return bad_args(cmd);
    const int expected = std::atoi(tok[1].c_str());
    if (static_cast<int>(app_.document().object_count()) != expected) {
      return make_error(ErrorCode::Internal,
                        "assert_objects: expected " + tok[1] + ", got " +
                            std::to_string(app_.document().object_count()));
    }
    assertions_ += 1;
    return ok_status();
  }
  if (cmd == "assert_dirty") {
    if (tok.size() != 2) return bad_args(cmd);
    const bool expected = tok[1] == "1";
    if (app_.dirty() != expected) {
      return make_error(ErrorCode::Internal,
                        std::string("assert_dirty: expected ") + tok[1]);
    }
    assertions_ += 1;
    return ok_status();
  }
  if (cmd == "assert_selected") {
    if (tok.size() != 2) return bad_args(cmd);
    const ObjectId id = require_object(tok[1], status);
    if (!status.ok()) return status;
    if (app_.primary_selection() != id) {
      return make_error(ErrorCode::Internal, "assert_selected: primary selection is not " + tok[1]);
    }
    assertions_ += 1;
    return ok_status();
  }
  if (cmd == "assert_position") {
    if (tok.size() != 5) return bad_args(cmd);
    const ObjectId id = require_object(tok[1], status);
    if (!status.ok()) return status;
    float expected[3];
    for (int i = 0; i < 3; ++i) {
      if (!parse_number(tok[2 + i], expected[i])) return bad_args(cmd);
    }
    const Vec3 actual = app_.document().find(id)->transform.position;
    if (std::abs(actual.x - expected[0]) > 1e-3f || std::abs(actual.y - expected[1]) > 1e-3f ||
        std::abs(actual.z - expected[2]) > 1e-3f) {
      return make_error(ErrorCode::Internal, "assert_position failed for " + tok[1]);
    }
    assertions_ += 1;
    return ok_status();
  }
  if (cmd == "minimap_demo") {
    if (tok.size() != 1) return bad_args(cmd);
    return minimap_demo();
  }
  if (cmd == "minimap_show") {
    if (tok.size() != 2) return bad_args(cmd);
    app_.set_minimap_visible(tok[1] == "1");
    return ok_status();
  }
  if (cmd == "minimap_focus") {
    float x = 0.0f, z = 0.0f;
    if (tok.size() != 3 || !parse_number(tok[1], x) || !parse_number(tok[2], z)) {
      return bad_args(cmd);
    }
    app_.minimap_view().set_center(world::WorldPosition{x, 0.0, z});
    return ok_status();
  }
  if (cmd == "minimap_zoom") {
    float factor = 0.0f;
    if (tok.size() != 2 || !parse_number(tok[1], factor)) return bad_args(cmd);
    MinimapView& view = app_.minimap_view();
    view.zoom_at(view.width_px * 0.5f, view.height_px * 0.5f, factor);
    return ok_status();
  }
  if (cmd == "minimap_pan") {
    float dx = 0.0f, dy = 0.0f;
    if (tok.size() != 3 || !parse_number(tok[1], dx) || !parse_number(tok[2], dy)) {
      return bad_args(cmd);
    }
    app_.minimap_view().pan_pixels(dx, dy);
    return ok_status();
  }
  if (cmd == "assert_minimap_state") {
    if (tok.size() != 4) return bad_args(cmd);
    if (app_.minimap_partition() == nullptr) {
      return make_error(ErrorCode::Internal, "assert_minimap_state: no partition attached");
    }
    const world::ChunkCoord coord{std::atoi(tok[1].c_str()), std::atoi(tok[2].c_str())};
    const std::string actual = chunk_state_name(app_.minimap_partition()->state(coord));
    if (actual != tok[3]) {
      return make_error(ErrorCode::Internal,
                        "assert_minimap_state: chunk (" + tok[1] + "," + tok[2] +
                            ") expected " + tok[3] + ", got " + actual);
    }
    assertions_ += 1;
    return ok_status();
  }
  if (cmd == "assert_minimap_centers") {
    if (tok.size() != 2) return bad_args(cmd);
    if (app_.minimap_partition() == nullptr) {
      return make_error(ErrorCode::Internal, "assert_minimap_centers: no partition attached");
    }
    const int expected = std::atoi(tok[1].c_str());
    const int actual = static_cast<int>(app_.minimap_partition()->load_centers().size());
    if (actual != expected) {
      return make_error(ErrorCode::Internal,
                        "assert_minimap_centers: expected " + tok[1] + ", got " +
                            std::to_string(actual));
    }
    assertions_ += 1;
    return ok_status();
  }
  if (cmd == "assert_minimap_actors") {
    if (tok.size() != 2) return bad_args(cmd);
    const int expected = std::atoi(tok[1].c_str());
    const int actual = static_cast<int>(app_.minimap_snapshot().actors.size());
    if (actual != expected) {
      return make_error(ErrorCode::Internal,
                        "assert_minimap_actors: expected " + tok[1] + ", got " +
                            std::to_string(actual));
    }
    assertions_ += 1;
    return ok_status();
  }
  if (cmd == "assert_minimap_actor") {
    float x = 0.0f, z = 0.0f;
    if (tok.size() != 4 || !parse_number(tok[2], x) || !parse_number(tok[3], z)) {
      return bad_args(cmd);
    }
    const bool want_player = tok[1] == "player";
    const bool want_selected = tok[1] == "selected";
    if (!want_player && !want_selected) return bad_args(cmd);
    bool found = false;
    for (const MinimapActorMark& mark : app_.minimap_snapshot().actors) {
      if ((want_player && mark.player) || (want_selected && mark.selected)) {
        found = std::abs(mark.position.x - x) < 1e-9 &&
                std::abs(mark.position.z - z) < 1e-9;
      }
    }
    if (!found) {
      return make_error(ErrorCode::Internal,
                        "assert_minimap_actor: " + tok[1] + " not at (" + tok[2] +
                            "," + tok[3] + ")");
    }
    assertions_ += 1;
    return ok_status();
  }
  if (cmd == "assert_minimap_actor_near") {
    float x = 0.0f, z = 0.0f, tol = 0.0f;
    if (tok.size() != 5 || !parse_number(tok[2], x) || !parse_number(tok[3], z) ||
        !parse_number(tok[4], tol)) {
      return bad_args(cmd);
    }
    const bool want_player = tok[1] == "player";
    const bool want_selected = tok[1] == "selected";
    if (!want_player && !want_selected) return bad_args(cmd);
    bool found = false;
    for (const MinimapActorMark& mark : app_.minimap_snapshot().actors) {
      if ((want_player && mark.player) || (want_selected && mark.selected)) {
        found = std::abs(mark.position.x - x) <= tol &&
                std::abs(mark.position.z - z) <= tol;
      }
    }
    if (!found) {
      return make_error(ErrorCode::Internal,
                        "assert_minimap_actor_near: " + tok[1] + " not near (" +
                            tok[2] + "," + tok[3] + ") tol " + tok[4]);
    }
    assertions_ += 1;
    return ok_status();
  }
  if (cmd == "minimap_click") {
    float x = 0.0f, z = 0.0f;
    if (tok.size() != 3 || !parse_number(tok[1], x) || !parse_number(tok[2], z)) {
      return bad_args(cmd);
    }
    return app_.minimap_teleport().click_at_world(
        x, z, app_.minimap_player_actor(), app_.minimap_selected_actor());
  }
  if (cmd == "minimap_target") {
    if (tok.size() != 2) return bad_args(cmd);
    if (tok[1] == "player") {
      app_.minimap_teleport().set_target(MinimapTeleportTarget::Player);
    } else if (tok[1] == "selected") {
      app_.minimap_teleport().set_target(MinimapTeleportTarget::Selected);
    } else {
      return bad_args(cmd);
    }
    return ok_status();
  }
  if (cmd == "minimap_destroy_actor") {
    // Phase D destruction-boundary evidence: destroy a demo
    // actor through the real world/physics/service lifecycle
    // (object + body + service notification), never by editing
    // minimap state.
    if (tok.size() != 2) return bad_args(cmd);
    if (demo_instance_ == nullptr) {
      return make_error(ErrorCode::NotInitialized,
                        "minimap_destroy_actor: minimap_demo has not run");
    }
    const world::WorldObjectId actor = tok[1] == "player"
                                           ? app_.minimap_player_actor()
                                           : app_.minimap_selected_actor();
    if (tok[1] != "player" && tok[1] != "selected") return bad_args(cmd);
    demo_instance_->destroy_object(actor);
    if (demo_physics_ != nullptr) {
      (void)demo_physics_->unregister_body(actor);
    }
    if (demo_service_ != nullptr) demo_service_->notify_actor_destroyed(actor);
    return ok_status();
  }
  if (cmd == "minimap_teleport_cancel") {
    if (tok.size() != 1) return bad_args(cmd);
    return app_.minimap_teleport().cancel_active();
  }
  if (cmd == "minimap_drive") {
    if (tok.size() != 2) return bad_args(cmd);
    return minimap_drive(std::atoi(tok[1].c_str()));
  }
  if (cmd == "assert_minimap_teleport") {
    if (tok.size() != 2) return bad_args(cmd);
    app_.minimap_teleport().refresh_status();
    const std::string actual = app_.minimap_teleport().status_view().state_text;
    if (actual != tok[1]) {
      return make_error(ErrorCode::Internal,
                        "assert_minimap_teleport: expected " + tok[1] + ", got " +
                            actual + " (" +
                            app_.minimap_teleport().status_view().reason_text + ")");
    }
    assertions_ += 1;
    return ok_status();
  }
  if (cmd == "assert_minimap_teleport_grade") {
    if (tok.size() != 2) return bad_args(cmd);
    app_.minimap_teleport().refresh_status();
    const std::string actual = app_.minimap_teleport().status_view().grade_text;
    if (actual != tok[1]) {
      return make_error(ErrorCode::Internal,
                        "assert_minimap_teleport_grade: expected " + tok[1] +
                            ", got " + actual);
    }
    assertions_ += 1;
    return ok_status();
  }
  if (cmd == "assert_actor_body_at") {
    float x = 0.0f, z = 0.0f, tol = 0.0f;
    if (tok.size() != 5 || !parse_number(tok[2], x) || !parse_number(tok[3], z) ||
        !parse_number(tok[4], tol)) {
      return bad_args(cmd);
    }
    if (demo_physics_ == nullptr) {
      return make_error(ErrorCode::NotInitialized,
                        "assert_actor_body_at: minimap_demo has not run");
    }
    const world::WorldObjectId actor = tok[1] == "player"
                                           ? app_.minimap_player_actor()
                                           : app_.minimap_selected_actor();
    auto body = demo_physics_->body_state(actor);
    if (!body) return body.error();
    if (std::abs(body.value().position.x - x) > tol ||
        std::abs(body.value().position.z - z) > tol) {
      return make_error(ErrorCode::Internal,
                        "assert_actor_body_at: " + tok[1] + " body not near (" +
                            tok[2] + "," + tok[3] + ") tol " + tok[4]);
    }
    assertions_ += 1;
    return ok_status();
  }
  return make_error(ErrorCode::InvalidArgument, "script: unknown command '" + cmd + "'");
}

}  // namespace wf::editor
