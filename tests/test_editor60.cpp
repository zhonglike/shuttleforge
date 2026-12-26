// Sixtieth cut B group: editor step 10 data layers --
// physics panel data (collider kinds/dimensions,
// trigger, layer/mask bits, friction/restitution,
// rigid body mass-or-kinematic, damping, gravity
// scale, CCD mode, sleep thresholds, constraint axis
// mask, transactional refusals), audio panel data
// (mixer bus tree with cycle refusal, volume dB,
// mute/solo audibility, effect chain cap, spatial
// attenuation/HRTF/priority, voice cap selection),
// input mapping data (actions/axes, key bindings,
// shared-key conflict detection, deadzone/sensitivity
// shaping, deterministic serialization round-trip).
// Own main, single TU, header-only. Real-window GUI /
// physics simulation / audio device / real input
// NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_editor60.cpp -o /tmp/t60editor
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "weftforge/editor/editor_audio60.h"
#include "weftforge/editor/editor_input60.h"
#include "weftforge/editor/editor_physics60.h"

namespace {
int g_checks = 0;
int g_fail = 0;
void check(bool cond, const char* what) {
  ++g_checks;
  if (!cond) {
    ++g_fail;
    std::printf("FAIL %s\n", what);
  }
}
bool contains(const std::string& s, const char* needle) {
  return s.find(needle) != std::string::npos;
}
bool near(double a, double b, double eps = 1e-9) {
  return std::fabs(a - b) <= eps;
}
const double kNan = std::numeric_limits<double>::quiet_NaN();
const double kInf = std::numeric_limits<double>::infinity();

// ---- physics -------------------------------------------------------
namespace phys = wf::editor::physics60;

phys::Collider box_collider(const std::string& id) {
  phys::Collider collider;
  collider.id = id;
  collider.kind = phys::ColliderKind::Box;
  collider.half_extents[0] = 0.5;
  collider.half_extents[1] = 1.0;
  collider.half_extents[2] = 2.0;
  return collider;
}
phys::Collider capsule_collider(const std::string& id) {
  phys::Collider collider;
  collider.id = id;
  collider.kind = phys::ColliderKind::Capsule;
  collider.radius = 0.5;
  collider.height = 2.0;
  return collider;
}
phys::RigidBody body_for(const std::string& id,
                         const std::string& collider_id) {
  phys::RigidBody body;
  body.id = id;
  body.collider_id = collider_id;
  return body;
}

void test_collider_validation() {
  check(!phys::kRealWindowVerified &&
            !phys::kPhysicsSimulationVerified,
        "physics60 not verified flags");
  check(phys::validate_collider(box_collider("crate")).empty(),
        "valid box passes");
  check(phys::validate_collider(capsule_collider("hero"))
            .empty(),
        "valid capsule passes");
  phys::Collider collider = box_collider("crate");
  collider.id = "bad id";
  check(contains(phys::validate_collider(collider),
                 "PhysicsColliderIdInvalid"),
        "collider id named");
  collider = box_collider("crate");
  collider.half_extents[1] = 0.0;
  std::string err = phys::validate_collider(collider);
  check(contains(err, "PhysicsDimensionOutOfRange") &&
            contains(err, "field=half_extents.y") &&
            contains(err, "id=crate"),
        "box zero half extent named with field");
  collider = box_collider("crate");
  collider.half_extents[0] = -1.0;
  check(contains(phys::validate_collider(collider),
                 "PhysicsDimensionOutOfRange"),
        "box negative half extent named");
  collider = box_collider("crate");
  collider.half_extents[2] = kNan;
  check(contains(phys::validate_collider(collider),
                 "PhysicsDimensionNotFinite"),
        "box NaN half extent named");
  collider = box_collider("crate");
  collider.half_extents[0] = phys::kMaxDimension + 1.0;
  check(contains(phys::validate_collider(collider),
                 "PhysicsDimensionOutOfRange"),
        "box over dimension cap named");
  collider = box_collider("ball");
  collider.kind = phys::ColliderKind::Sphere;
  collider.radius = 0.0;
  check(contains(phys::validate_collider(collider),
                 "field=radius"),
        "sphere zero radius named");
  collider = capsule_collider("hero");
  collider.height = 0.9;  // < diameter 1.0
  err = phys::validate_collider(collider);
  check(contains(err, "PhysicsCapsuleHeightTooSmall") &&
            contains(err, "id=hero"),
        "capsule height under diameter named");
  collider = capsule_collider("hero");
  collider.height = 1.0;  // exactly the diameter: a sphere
  check(phys::validate_collider(collider).empty(),
        "capsule height == diameter valid");
  collider = box_collider("terrain");
  collider.kind = phys::ColliderKind::Mesh;
  check(contains(phys::validate_collider(collider),
                 "PhysicsMeshAssetInvalid"),
        "mesh without asset named");
  collider.mesh_asset_id = "mesh_terrain";
  check(phys::validate_collider(collider).empty(),
        "mesh with asset valid");
  // Inert dimension fields for a kind are not policed.
  collider = box_collider("crate");
  collider.radius = -5.0;
  collider.height = -5.0;
  check(phys::validate_collider(collider).empty(),
        "box inert radius/height ignored");
  collider = box_collider("ball");
  collider.kind = phys::ColliderKind::Sphere;
  collider.radius = 1.0;
  collider.half_extents[0] = -5.0;
  check(phys::validate_collider(collider).empty(),
        "sphere inert half extents ignored");
  check(std::string(phys::collider_kind_name(
            phys::ColliderKind::Capsule)) == "capsule",
        "collider kind name stable");
}

void test_collider_material_and_layers() {
  phys::Collider collider = box_collider("crate");
  collider.layer = phys::kMaxLayers;  // 32, out of 0..31
  std::string err = phys::validate_collider(collider);
  check(contains(err, "PhysicsLayerOutOfRange") &&
            contains(err, "layer=32"),
        "layer over 31 named");
  collider = box_collider("crate");
  collider.layer = 31;
  check(phys::validate_collider(collider).empty(),
        "layer 31 valid");
  collider = box_collider("crate");
  collider.collision_mask = 0;
  check(contains(phys::validate_collider(collider),
                 "PhysicsCollisionMaskEmpty"),
        "empty collision mask named");
  collider = box_collider("crate");
  collider.static_friction = -0.1;
  err = phys::validate_collider(collider);
  check(contains(err, "PhysicsFrictionOutOfRange") &&
            contains(err, "field=static_friction"),
        "static friction negative named with field");
  collider = box_collider("crate");
  collider.dynamic_friction = phys::kMaxFriction + 0.5;
  err = phys::validate_collider(collider);
  check(contains(err, "PhysicsFrictionOutOfRange") &&
            contains(err, "field=dynamic_friction"),
        "dynamic friction over cap named with field");
  collider = box_collider("crate");
  collider.restitution = 1.5;
  check(contains(phys::validate_collider(collider),
                 "PhysicsRestitutionOutOfRange"),
        "restitution over one named");
  collider = box_collider("crate");
  collider.restitution = kInf;
  check(contains(phys::validate_collider(collider),
                 "PhysicsRestitutionNotFinite"),
        "restitution inf named");
  collider = box_collider("crate");
  collider.is_trigger = true;
  collider.restitution = 1.0;
  check(phys::validate_collider(collider).empty(),
        "trigger with full restitution valid");
  // Layer interaction is symmetric in the masks.
  phys::Collider a = box_collider("a");
  a.layer = 1;
  a.collision_mask = phys::layer_bit(2);
  phys::Collider b = box_collider("b");
  b.layer = 2;
  b.collision_mask = phys::layer_bit(1);
  check(phys::layers_collide(a, b) && phys::layers_collide(b, a),
        "mutual masks collide");
  b.collision_mask = phys::layer_bit(3);
  check(!phys::layers_collide(a, b),
        "one-sided mask does not collide");
  check(phys::layer_bit(0) == 1u &&
            phys::layer_bit(31) == 0x80000000u &&
            phys::layer_bit(32) == 0u,
        "layer bit edges");
}

void test_body_validation() {
  check(phys::validate_body(body_for("crate_body", "crate"))
            .empty(),
        "valid dynamic body passes");
  phys::RigidBody body = body_for("crate_body", "crate");
  body.mass = 0.0;
  std::string err = phys::validate_body(body);
  check(contains(err, "PhysicsMassOutOfRange") &&
            contains(err, "id=crate_body"),
        "dynamic zero mass named");
  body = body_for("lift", "lift_box");
  body.kinematic = true;
  body.mass = 0.0;
  check(phys::validate_body(body).empty(),
        "kinematic zero mass valid");
  body.mass = -1.0;
  check(contains(phys::validate_body(body),
                 "PhysicsMassOutOfRange"),
        "kinematic negative mass named");
  body = body_for("crate_body", "crate");
  body.mass = kNan;
  check(contains(phys::validate_body(body),
                 "PhysicsMassNotFinite"),
        "mass NaN named");
  body = body_for("crate_body", "crate");
  body.mass = phys::kMaxMass + 1.0;
  check(contains(phys::validate_body(body),
                 "PhysicsMassOutOfRange"),
        "mass over cap named");
  body = body_for("crate_body", "crate");
  body.linear_damping = -0.5;
  err = phys::validate_body(body);
  check(contains(err, "PhysicsDampingOutOfRange") &&
            contains(err, "field=linear_damping"),
        "linear damping negative named with field");
  body = body_for("crate_body", "crate");
  body.angular_damping = phys::kMaxDamping + 1.0;
  err = phys::validate_body(body);
  check(contains(err, "PhysicsDampingOutOfRange") &&
            contains(err, "field=angular_damping"),
        "angular damping over cap named with field");
  body = body_for("crate_body", "crate");
  body.gravity_scale = -1.0;  // inverted gravity is legal
  check(phys::validate_body(body).empty(),
        "negative gravity scale valid");
  body.gravity_scale = phys::kMaxGravityScale + 1.0;
  check(contains(phys::validate_body(body),
                 "PhysicsGravityScaleOutOfRange"),
        "gravity scale over cap named");
  body = body_for("crate_body", "crate");
  body.sleep_threshold = -0.01;
  err = phys::validate_body(body);
  check(contains(err, "PhysicsSleepThresholdOutOfRange") &&
            contains(err, "field=sleep_threshold"),
        "sleep threshold negative named with field");
  body = body_for("crate_body", "crate");
  body.angular_sleep_threshold = kInf;
  err = phys::validate_body(body);
  check(contains(err, "PhysicsSleepThresholdNotFinite") &&
            contains(err, "field=angular_sleep_threshold"),
        "angular sleep inf named with field");
  body = body_for("crate_body", "crate");
  body.constraint_mask = phys::kConstraintFreezePosX |
                         phys::kConstraintFreezeRotZ;
  check(phys::validate_body(body).empty() &&
            phys::axis_frozen(body, phys::kConstraintFreezePosX) &&
            !phys::axis_frozen(body, phys::kConstraintFreezePosY) &&
            phys::frozen_axis_count(body) == 2,
        "constraint axis mask helpers");
  body.constraint_mask = 1u << 6;  // beyond the six axes
  check(contains(phys::validate_body(body),
                 "PhysicsConstraintMaskInvalid"),
        "constraint bit beyond axes named");
  body = body_for("crate_body", "");
  check(contains(phys::validate_body(body),
                 "PhysicsBodyColliderInvalid"),
        "empty collider reference named");
  check(std::string(phys::ccd_mode_name(
            phys::CcdMode::Continuous)) == "continuous",
        "ccd mode name stable");
}

void test_physics_panel_transactions() {
  phys::PhysicsPanel panel;
  check(phys::add_collider(&panel, box_collider("crate"))
            .empty() &&
            phys::add_collider(&panel, capsule_collider("hero"))
                .empty() &&
            phys::add_body(&panel, body_for("crate_body", "crate"))
                .empty(),
        "panel adds pass");
  check(phys::validate_panel(panel).empty() &&
            panel.find_collider("hero") != nullptr &&
            panel.find_body("ghost") == nullptr,
        "panel valid, find works");
  const phys::PhysicsPanel snapshot = panel;
  check(contains(phys::add_collider(&panel, box_collider("crate")),
                 "PhysicsColliderIdDuplicate") &&
            panel == snapshot,
        "duplicate collider refused, document untouched");
  phys::Collider bad = box_collider("bad");
  bad.half_extents[0] = 0.0;
  check(contains(phys::add_collider(&panel, bad),
                 "PhysicsDimensionOutOfRange") &&
            panel == snapshot,
        "invalid collider refused, document untouched");
  check(contains(phys::add_body(&panel,
                                body_for("ghost_body", "ghost")),
                 "PhysicsBodyColliderDangling") &&
            panel == snapshot,
        "dangling body refused, document untouched");
  check(contains(phys::add_body(&panel,
                                body_for("second", "crate")),
                 "PhysicsColliderDrivenTwice") &&
            panel == snapshot,
        "collider driven twice refused, untouched");
  check(contains(phys::add_body(
                     &panel, body_for("crate_body", "hero")),
                 "PhysicsBodyIdDuplicate") &&
            panel == snapshot,
        "duplicate body refused, document untouched");
  // Update path: valid edit lands, invalid edit does not.
  phys::Collider edited = box_collider("crate");
  edited.is_trigger = true;
  check(phys::update_collider(&panel, edited).empty() &&
            panel.find_collider("crate")->is_trigger,
        "update collider lands");
  const phys::PhysicsPanel after_edit = panel;
  edited.restitution = 2.0;
  check(contains(phys::update_collider(&panel, edited),
                 "PhysicsRestitutionOutOfRange") &&
            panel == after_edit,
        "invalid update refused, document untouched");
  check(contains(phys::update_collider(&panel,
                                       box_collider("ghost")),
                 "PhysicsColliderUnknown") &&
            panel == after_edit,
        "update unknown collider named, untouched");
  phys::RigidBody moved = body_for("crate_body", "ghost");
  check(contains(phys::update_body(&panel, moved),
                 "PhysicsBodyColliderDangling") &&
            panel == after_edit,
        "body update to dangling refused, untouched");
  // Removal guards.
  check(contains(phys::remove_collider(&panel, "crate"),
                 "PhysicsColliderInUse") &&
            panel == after_edit,
        "remove driven collider named, untouched");
  check(phys::remove_body(&panel, "crate_body").empty() &&
            phys::remove_collider(&panel, "crate").empty() &&
            panel.colliders.size() == 1 && panel.bodies.empty(),
        "remove body then collider");
  check(contains(phys::remove_body(&panel, "crate_body"),
                 "PhysicsBodyUnknown") &&
            contains(phys::remove_collider(&panel, "crate"),
                     "PhysicsColliderUnknown"),
        "remove unknown named");
  // Panel caps are named before per-entry checks.
  phys::PhysicsPanel huge;
  for (std::size_t i = 0; i < phys::kMaxColliders + 1; ++i)
    huge.colliders.push_back(
        box_collider("c_" + std::to_string(i)));
  check(contains(phys::validate_panel(huge),
                 "PhysicsColliderCountInvalid"),
        "collider cap named");
  check(contains(phys::describe_panel(panel), "NOT_VERIFIED") &&
            contains(phys::describe_panel(panel), "colliders=1"),
        "physics describe carries NOT_VERIFIED");
}

void test_collider_volume() {
  check(near(phys::collider_volume(box_collider("crate")), 8.0),
        "box volume");
  phys::Collider ball = box_collider("ball");
  ball.kind = phys::ColliderKind::Sphere;
  ball.radius = 1.0;
  check(near(phys::collider_volume(ball), 4.18879020479, 1e-9),
        "sphere volume");
  check(near(phys::collider_volume(capsule_collider("hero")),
             1.30899693899, 1e-9),
        "capsule volume cylinder plus caps");
  phys::Collider mesh = box_collider("terrain");
  mesh.kind = phys::ColliderKind::Mesh;
  mesh.mesh_asset_id = "mesh_terrain";
  check(phys::collider_volume(mesh) == -1.0,
        "mesh volume sentinel");
  phys::Collider bad = box_collider("bad");
  bad.half_extents[0] = 0.0;
  check(phys::collider_volume(bad) == -1.0,
        "invalid collider volume sentinel");
}

// ---- audio ---------------------------------------------------------
namespace aud = wf::editor::audio60;

aud::MixerBus bus(const std::string& id,
                  const std::string& parent, double db = 0.0) {
  aud::MixerBus entry;
  entry.id = id;
  entry.parent_id = parent;
  entry.volume_db = db;
  return entry;
}
aud::SpatialSource source(const std::string& id,
                          const std::string& bus_id) {
  aud::SpatialSource entry;
  entry.id = id;
  entry.bus_id = bus_id;
  return entry;
}
aud::AudioPanel sample_panel() {
  aud::AudioPanel panel;
  (void)aud::add_bus(&panel, bus("master", "", -3.0));
  (void)aud::add_bus(&panel, bus("music", "master", -6.0));
  (void)aud::add_bus(&panel, bus("sfx", "master", -1.0));
  (void)aud::add_bus(&panel, bus("drums", "music", -2.0));
  return panel;
}

void test_bus_validation() {
  check(!aud::kRealWindowVerified && !aud::kAudioDeviceVerified,
        "audio60 not verified flags");
  check(aud::validate_bus(bus("master", "")).empty(),
        "valid master bus passes");
  aud::MixerBus entry = bus("bad id", "");
  check(contains(aud::validate_bus(entry), "AudioBusIdInvalid"),
        "bus id named");
  entry = bus("music", "music");
  check(contains(aud::validate_bus(entry), "AudioBusParentSelf"),
        "bus parent self named");
  entry = bus("music", "master", aud::kMaxVolumeDb + 1.0);
  std::string err = aud::validate_bus(entry);
  check(contains(err, "AudioVolumeOutOfRange") &&
            contains(err, "id=music"),
        "bus volume over cap named with id");
  entry = bus("music", "master", aud::kMinVolumeDb - 1.0);
  check(contains(aud::validate_bus(entry),
                 "AudioVolumeOutOfRange"),
        "bus volume under floor named");
  entry = bus("music", "master", kNan);
  check(contains(aud::validate_bus(entry),
                 "AudioVolumeNotFinite"),
        "bus volume NaN named");
  entry = bus("music", "master", aud::kMinVolumeDb);
  check(aud::validate_bus(entry).empty(),
        "bus volume at floor valid");
  entry = bus("music", "master");
  for (std::size_t i = 0; i < aud::kMaxEffectSlotsPerBus + 1;
       ++i)
    entry.effects.push_back(aud::EffectSlot{});
  err = aud::validate_bus(entry);
  check(contains(err, "AudioEffectSlotCountInvalid") &&
            contains(err, "id=music"),
        "effect chain over slot cap named");
  entry = bus("music", "master");
  aud::EffectSlot slot;
  slot.kind = aud::EffectKind::Delay;
  slot.wet_mix = 1.5;
  entry.effects.push_back(slot);
  err = aud::validate_bus(entry);
  check(contains(err, "AudioEffectWetMixOutOfRange") &&
            contains(err, "slot=0"),
        "effect wet mix over one named with slot");
  entry.effects[0].wet_mix = kInf;
  check(contains(aud::validate_bus(entry),
                 "AudioEffectWetMixNotFinite"),
        "effect wet mix inf named");
  entry.effects[0].wet_mix = 1.0;
  check(aud::validate_bus(entry).empty() &&
            std::string(aud::effect_kind_name(
                aud::EffectKind::Delay)) == "delay",
        "effect at full wet valid, kind name stable");
}

void test_bus_tree() {
  aud::AudioPanel panel = sample_panel();
  check(aud::validate_panel(panel).empty() &&
            panel.buses.size() == 4,
        "sample bus tree valid");
  check(aud::bus_depth(panel, "master") == 0 &&
            aud::bus_depth(panel, "music") == 1 &&
            aud::bus_depth(panel, "drums") == 2 &&
            aud::bus_depth(panel, "ghost") == -1,
        "bus depths");
  const aud::AudioPanel snapshot = panel;
  check(contains(aud::add_bus(&panel, bus("other", "")),
                 "AudioBusRootCountInvalid") &&
            panel == snapshot,
        "second root refused, document untouched");
  check(contains(aud::add_bus(&panel, bus("music", "master")),
                 "AudioBusIdDuplicate") &&
            panel == snapshot,
        "duplicate bus refused, document untouched");
  check(contains(aud::add_bus(&panel, bus("orphan", "ghost")),
                 "AudioBusParentDangling") &&
            panel == snapshot,
        "dangling parent refused, document untouched");
  // Reparenting into a cycle is refused with the path.
  const std::string cycle =
      aud::set_bus_parent(&panel, "music", "drums");
  check(contains(cycle, "AudioBusParentCycle") &&
            contains(cycle, "music->drums->music") &&
            panel == snapshot,
        "reparent cycle named with path, untouched");
  check(contains(aud::set_bus_parent(&panel, "ghost", "master"),
                 "AudioBusUnknown") &&
            panel == snapshot,
        "reparent unknown named, untouched");
  check(aud::set_bus_parent(&panel, "drums", "sfx").empty() &&
            aud::bus_depth(panel, "drums") == 2,
        "reparent to sibling branch lands");
  // Directly built cyclic panel is named too.
  aud::AudioPanel cyclic;
  cyclic.buses = {bus("master", ""), bus("aaa", "bbb"),
                  bus("bbb", "aaa")};
  const std::string cycle_err = aud::validate_panel(cyclic);
  check(contains(cycle_err, "AudioBusParentCycle") &&
            contains(cycle_err, "aaa->bbb->aaa"),
        "direct cycle named with path");
  aud::AudioPanel rootless;
  rootless.buses = {bus("aaa", "bbb"), bus("bbb", "aaa")};
  check(contains(aud::validate_panel(rootless),
                 "AudioBusRootCountInvalid"),
        "rootless panel named");
  // Depth cap.
  aud::AudioPanel deep;
  deep.buses.push_back(bus("master", ""));
  std::string parent = "master";
  for (std::size_t i = 1; i <= aud::kMaxBusDepth + 1; ++i) {
    const std::string id = "deep_" + std::to_string(i);
    deep.buses.push_back(bus(id, parent));
    parent = id;
  }
  check(contains(aud::validate_panel(deep), "AudioBusTooDeep"),
        "bus depth cap named");
  // Bus cap.
  aud::AudioPanel huge;
  for (std::size_t i = 0; i < aud::kMaxBuses + 1; ++i)
    huge.buses.push_back(bus("b_" + std::to_string(i), ""));
  check(contains(aud::validate_panel(huge),
                 "AudioBusCountInvalid"),
        "bus cap named");
  // Removal guards.
  panel = sample_panel();
  (void)aud::add_source(&panel, source("kick", "drums"));
  const aud::AudioPanel guarded = panel;
  check(contains(aud::remove_bus(&panel, "music"),
                 "AudioBusInUse") &&
            panel == guarded,
        "remove bus with child named, untouched");
  check(contains(aud::remove_bus(&panel, "drums"),
                 "AudioBusInUse") &&
            contains(aud::remove_bus(&panel, "drums"),
                     "routed_source=kick") &&
            panel == guarded,
        "remove bus with routed source named, untouched");
  check(aud::remove_source(&panel, "kick").empty() &&
            aud::remove_bus(&panel, "drums").empty() &&
            panel.buses.size() == 3,
        "remove source then bus");
  check(contains(aud::remove_bus(&panel, "drums"),
                 "AudioBusUnknown") &&
            contains(aud::remove_source(&panel, "kick"),
                     "AudioSourceUnknown"),
        "remove unknown named");
}

void test_bus_audibility_and_gain() {
  aud::AudioPanel panel = sample_panel();
  const aud::EffectiveGain drums =
      aud::effective_gain(panel, "drums");
  check(drums.ok() && drums.audible &&
            near(drums.gain_db, -11.0),
        "effective gain sums to master");
  check(contains(aud::effective_gain(panel, "ghost").error,
                 "AudioBusUnknown"),
        "effective gain unknown named");
  check(aud::bus_audible(panel, "drums") &&
            aud::bus_audible(panel, "sfx") &&
            !aud::bus_audible(panel, "ghost"),
        "all audible without mute/solo");
  aud::MixerBus music = bus("music", "master", -6.0);
  music.muted = true;
  check(aud::update_bus(&panel, music).empty() &&
            !aud::bus_audible(panel, "music") &&
            !aud::bus_audible(panel, "drums") &&
            aud::bus_audible(panel, "sfx") &&
            !aud::effective_gain(panel, "drums").audible,
        "muted ancestor silences branch");
  music.muted = false;
  music.solo = true;
  check(aud::update_bus(&panel, music).empty() &&
            aud::bus_audible(panel, "music") &&
            aud::bus_audible(panel, "drums") &&
            aud::bus_audible(panel, "master") &&
            !aud::bus_audible(panel, "sfx"),
        "solo keeps branch and master path only");
  aud::MixerBus drums_bus = bus("drums", "music", -2.0);
  drums_bus.muted = true;
  check(aud::update_bus(&panel, drums_bus).empty() &&
            !aud::bus_audible(panel, "drums") &&
            aud::bus_audible(panel, "music"),
        "mute wins inside solo branch");
  check(near(aud::db_to_linear(0.0), 1.0) &&
            near(aud::db_to_linear(-20.0), 0.1) &&
            near(aud::db_to_linear(20.0), 10.0) &&
            aud::db_to_linear(kNan) == -1.0,
        "db to linear conversion");
}

void test_source_validation() {
  check(aud::validate_source(source("kick", "drums")).empty(),
        "valid source passes");
  aud::SpatialSource entry = source("kick", "drums");
  entry.min_distance = 0.0;
  check(contains(aud::validate_source(entry),
                 "AudioMinDistanceOutOfRange"),
        "min distance zero named");
  entry = source("kick", "drums");
  entry.min_distance = 10.0;
  entry.max_distance = 10.0;
  std::string err = aud::validate_source(entry);
  check(contains(err, "AudioMaxDistanceOutOfRange") &&
            contains(err, "id=kick"),
        "max distance not above min named");
  entry.max_distance = 5.0;
  check(contains(aud::validate_source(entry),
                 "AudioMaxDistanceOutOfRange"),
        "max distance below min named");
  entry = source("kick", "drums");
  entry.max_distance = aud::kMaxDistance + 1.0;
  check(contains(aud::validate_source(entry),
                 "AudioMaxDistanceOutOfRange"),
        "max distance over cap named");
  entry = source("kick", "drums");
  entry.min_distance = kNan;
  check(contains(aud::validate_source(entry),
                 "AudioDistanceNotFinite"),
        "distance NaN named");
  entry = source("kick", "drums");
  entry.priority = aud::kMaxPriority + 1;
  check(contains(aud::validate_source(entry),
                 "AudioPriorityOutOfRange"),
        "priority over cap named");
  entry = source("kick", "drums");
  entry.volume_db = aud::kMaxVolumeDb + 6.0;
  check(contains(aud::validate_source(entry),
                 "AudioVolumeOutOfRange"),
        "source volume over cap named");
  entry = source("kick", "");
  check(contains(aud::validate_source(entry),
                 "AudioSourceBusInvalid"),
        "empty bus route named");
  check(std::string(aud::attenuation_model_name(
            aud::AttenuationModel::Inverse)) == "inverse",
        "attenuation model name stable");
}

void test_audio_panel_sources_and_voices() {
  aud::AudioPanel panel = sample_panel();
  panel.max_voices = 2;
  aud::SpatialSource kick = source("kick", "drums");
  kick.priority = 10;
  kick.hrtf = true;
  aud::SpatialSource snare = source("snare", "drums");
  snare.priority = 200;
  aud::SpatialSource hat = source("hat", "drums");
  hat.priority = 100;
  check(aud::add_source(&panel, kick).empty() &&
            aud::add_source(&panel, snare).empty() &&
            aud::add_source(&panel, hat).empty(),
        "source adds pass");
  const aud::AudioPanel snapshot = panel;
  check(contains(aud::add_source(&panel, source("kick", "sfx")),
                 "AudioSourceIdDuplicate") &&
            panel == snapshot,
        "duplicate source refused, untouched");
  check(contains(aud::add_source(&panel, source("x", "ghost")),
                 "AudioSourceBusDangling") &&
            panel == snapshot,
        "dangling source route refused, untouched");
  // HRTF source against a panel with HRTF off.
  aud::AudioPanel no_hrtf = sample_panel();
  no_hrtf.hrtf_enabled = false;
  aud::SpatialSource spatial = source("voice", "sfx");
  spatial.hrtf = true;
  check(contains(aud::add_source(&no_hrtf, spatial),
                 "AudioSourceHrtfDisabled") &&
            no_hrtf.sources.empty(),
        "hrtf source with panel hrtf off refused, untouched");
  spatial.hrtf = false;
  check(aud::add_source(&no_hrtf, spatial).empty(),
        "non-hrtf source fine with hrtf off");
  // Voice cap range.
  aud::AudioPanel bad = sample_panel();
  bad.max_voices = 0;
  check(contains(aud::validate_panel(bad),
                 "AudioMaxVoicesOutOfRange"),
        "max voices zero named");
  bad.max_voices = aud::kMaxVoicesCap + 1;
  check(contains(aud::validate_panel(bad),
                 "AudioMaxVoicesOutOfRange"),
        "max voices over cap named");
  // Voice selection keeps highest priority first.
  const aud::VoiceSelection picked =
      aud::select_voices(panel, {"kick", "snare", "hat"});
  check(picked.ok() && picked.kept.size() == 2 &&
            picked.kept[0] == "snare" &&
            picked.kept[1] == "hat" &&
            picked.culled.size() == 1 &&
            picked.culled[0] == "kick",
        "voice selection culls lowest priority");
  const aud::VoiceSelection under =
      aud::select_voices(panel, {"kick", "hat"});
  check(under.ok() && under.kept.size() == 2 &&
            under.culled.empty(),
        "voice selection under cap keeps all");
  check(contains(aud::select_voices(panel, {"ghost"}).error,
                 "AudioSourceUnknown"),
        "voice candidate unknown named");
  check(contains(aud::select_voices(panel, {"kick", "kick"})
                     .error,
                 "AudioVoiceCandidateDuplicate"),
        "voice candidate duplicate named");
  // Update refusal leaves the document untouched.
  aud::SpatialSource broken = source("kick", "drums");
  broken.max_distance = 0.5;  // below min 1.0
  check(contains(aud::update_source(&panel, broken),
                 "AudioMaxDistanceOutOfRange") &&
            panel == snapshot,
        "invalid source update refused, untouched");
  check(contains(aud::describe_panel(panel), "NOT_VERIFIED") &&
            contains(aud::describe_panel(panel), "buses=4"),
        "audio describe carries NOT_VERIFIED");
}

void test_attenuation() {
  aud::SpatialSource entry = source("kick", "drums");
  entry.min_distance = 2.0;
  entry.max_distance = 12.0;
  entry.attenuation = aud::AttenuationModel::Linear;
  check(near(aud::attenuation_gain(entry, 0.0), 1.0) &&
            near(aud::attenuation_gain(entry, 2.0), 1.0) &&
            near(aud::attenuation_gain(entry, 7.0), 0.5) &&
            near(aud::attenuation_gain(entry, 12.0), 0.0) &&
            near(aud::attenuation_gain(entry, 100.0), 0.0),
        "linear attenuation curve");
  entry.attenuation = aud::AttenuationModel::Inverse;
  check(near(aud::attenuation_gain(entry, 4.0), 0.5) &&
            near(aud::attenuation_gain(entry, 1.0), 1.0),
        "inverse attenuation curve");
  entry.attenuation = aud::AttenuationModel::Exponential;
  check(near(aud::attenuation_gain(entry, 7.0), 0.25),
        "exponential attenuation curve");
  entry.attenuation = aud::AttenuationModel::None;
  check(near(aud::attenuation_gain(entry, 1000.0), 1.0),
        "no attenuation model stays full");
  check(aud::attenuation_gain(entry, -1.0) == -1.0 &&
            aud::attenuation_gain(entry, kNan) == -1.0,
        "attenuation caller errors sentinel");
}

// ---- input ---------------------------------------------------------
namespace inp = wf::editor::input60;

inp::InputAction button_action(const std::string& id) {
  inp::InputAction action;
  action.id = id;
  action.kind = inp::ActionKind::Button;
  return action;
}
inp::InputAction axis_action(const std::string& id) {
  inp::InputAction action;
  action.id = id;
  action.kind = inp::ActionKind::Axis;
  action.deadzone = 0.2;
  return action;
}
inp::KeyBinding binding(const std::string& action_id,
                        const std::string& key,
                        bool shared = false) {
  inp::KeyBinding entry;
  entry.action_id = action_id;
  entry.key = key;
  entry.allow_shared = shared;
  return entry;
}
inp::InputMap sample_map() {
  inp::InputMap map;
  (void)inp::add_action(&map, button_action("jump"));
  (void)inp::add_action(&map, button_action("confirm"));
  (void)inp::add_action(&map, axis_action("move_x"));
  (void)inp::add_binding(&map, binding("jump", "Space"));
  (void)inp::add_binding(&map,
                         binding("confirm", "Enter"));
  inp::KeyBinding stick = binding("move_x", "LeftStickX");
  (void)inp::add_binding(&map, stick);
  inp::KeyBinding left = binding("move_x", "KeyA");
  left.scale = -1.0;
  (void)inp::add_binding(&map, left);
  return map;
}

void test_action_and_binding_validation() {
  check(!inp::kRealWindowVerified && !inp::kRealInputVerified,
        "input60 not verified flags");
  check(inp::validate_action(button_action("jump")).empty() &&
            inp::validate_action(axis_action("move_x")).empty(),
        "valid actions pass");
  inp::InputAction action = axis_action("move_x");
  action.id = "bad id";
  check(contains(inp::validate_action(action),
                 "InputActionIdInvalid"),
        "action id named");
  action = axis_action("move_x");
  action.deadzone = -0.1;
  std::string err = inp::validate_action(action);
  check(contains(err, "InputDeadzoneOutOfRange") &&
            contains(err, "id=move_x"),
        "deadzone negative named with id");
  action.deadzone = inp::kMaxDeadzone + 0.04;
  check(contains(inp::validate_action(action),
                 "InputDeadzoneOutOfRange"),
        "deadzone over cap named");
  action = axis_action("move_x");
  action.deadzone = kNan;
  check(contains(inp::validate_action(action),
                 "InputDeadzoneNotFinite"),
        "deadzone NaN named");
  action = axis_action("move_x");
  action.sensitivity = 0.0;
  check(contains(inp::validate_action(action),
                 "InputSensitivityOutOfRange"),
        "sensitivity zero named");
  action.sensitivity = inp::kMaxSensitivity + 1.0;
  check(contains(inp::validate_action(action),
                 "InputSensitivityOutOfRange"),
        "sensitivity over cap named");
  action.sensitivity = kInf;
  check(contains(inp::validate_action(action),
                 "InputSensitivityNotFinite"),
        "sensitivity inf named");
  // Stored shaping is checked even for buttons.
  inp::InputAction button = button_action("jump");
  button.deadzone = 2.0;
  check(contains(inp::validate_action(button),
                 "InputDeadzoneOutOfRange"),
        "button stored deadzone still validated");
  check(inp::validate_binding(binding("jump", "Space")).empty(),
        "valid binding passes");
  inp::KeyBinding entry = binding("jump", "bad key");
  check(contains(inp::validate_binding(entry),
                 "InputBindingKeyInvalid"),
        "binding key named");
  entry = binding("move_x", "LeftStickX");
  entry.scale = 0.0;
  err = inp::validate_binding(entry);
  check(contains(err, "InputBindingScaleOutOfRange") &&
            contains(err, "key=LeftStickX"),
        "binding scale zero named with key");
  entry.scale = inp::kMaxBindingScale + 1.0;
  check(contains(inp::validate_binding(entry),
                 "InputBindingScaleOutOfRange"),
        "binding scale over cap named");
  entry.scale = -inp::kMaxBindingScale;
  check(inp::validate_binding(entry).empty(),
        "binding negative scale at cap valid");
  entry.scale = kNan;
  check(contains(inp::validate_binding(entry),
                 "InputBindingScaleNotFinite"),
        "binding scale NaN named");
  check(std::string(inp::action_kind_name(
            inp::ActionKind::Axis)) == "axis",
        "action kind name stable");
}

void test_input_map_transactions_and_conflicts() {
  inp::InputMap map = sample_map();
  check(inp::validate_map(map).empty() &&
            map.actions.size() == 3 && map.bindings.size() == 4,
        "sample map valid");
  check(map.find_action("jump") != nullptr &&
            map.bindings_for("move_x").size() == 2 &&
            map.actions_for_key("Space").size() == 1 &&
            map.actions_for_key("Space")[0] == "jump",
        "map lookups");
  const inp::InputMap snapshot = map;
  check(contains(inp::add_action(&map, button_action("jump")),
                 "InputActionIdDuplicate") &&
            map == snapshot,
        "duplicate action refused, document untouched");
  check(contains(inp::add_binding(&map, binding("ghost", "KeyG")),
                 "InputBindingActionDangling") &&
            map == snapshot,
        "dangling binding refused, untouched");
  check(contains(inp::add_binding(&map, binding("jump", "Space")),
                 "InputBindingDuplicate") &&
            map == snapshot,
        "duplicate binding refused, untouched");
  // Same key, second action, no shared mark: conflict.
  const std::string conflict =
      inp::add_binding(&map, binding("confirm", "Space"));
  check(contains(conflict, "InputKeyConflict") &&
            contains(conflict, "key=Space") &&
            contains(conflict, "actions=jump,confirm") &&
            map == snapshot,
        "key conflict named with actions, untouched");
  // Shared on only one side is still a conflict.
  check(contains(inp::add_binding(
                     &map, binding("confirm", "Space", true)),
                 "InputKeyConflict") &&
            map == snapshot,
        "one-sided shared mark still conflicts");
  // Mark the existing binding shared too: now it lands.
  check(inp::remove_binding(&map, "jump", "Space").empty() &&
            inp::add_binding(&map, binding("jump", "Space", true))
                .empty() &&
            inp::add_binding(
                &map, binding("confirm", "Space", true))
                .empty() &&
            inp::find_conflicts(map).empty() &&
            map.actions_for_key("Space").size() == 2,
        "both sides shared allows the key");
  // find_conflicts reports on a directly built map.
  inp::InputMap direct;
  direct.actions = {button_action("jump"),
                    button_action("confirm"),
                    button_action("pause")};
  direct.bindings = {binding("jump", "Space"),
                     binding("confirm", "Space"),
                     binding("pause", "Escape", true),
                     binding("jump", "Escape", true)};
  const std::vector<inp::KeyConflict> conflicts =
      inp::find_conflicts(direct);
  check(conflicts.size() == 1 && conflicts[0].key == "Space" &&
            conflicts[0].action_ids.size() == 2,
        "find_conflicts lists unshared key only");
  check(contains(inp::validate_map(direct), "InputKeyConflict"),
        "validate surfaces conflict");
  // Button bindings may not scale.
  inp::KeyBinding scaled = binding("jump", "KeyJ");
  scaled.scale = 2.0;
  const inp::InputMap before_scaled = map;
  check(contains(inp::add_binding(&map, scaled),
                 "InputButtonBindingScaleInvalid") &&
            map == before_scaled,
        "button binding scale refused, untouched");
  // Per-action binding cap.
  inp::InputMap many;
  (void)inp::add_action(&many, button_action("jump"));
  for (std::size_t i = 0; i < inp::kMaxBindingsPerAction; ++i)
    (void)inp::add_binding(
        &many, binding("jump", "Key" + std::to_string(i)));
  check(contains(inp::add_binding(&many, binding("jump", "KeyZ")),
                 "InputBindingsPerActionInvalid") &&
            many.bindings.size() == inp::kMaxBindingsPerAction,
        "per-action binding cap named, untouched");
  // Action cap.
  inp::InputMap huge;
  for (std::size_t i = 0; i < inp::kMaxActions + 1; ++i)
    huge.actions.push_back(
        button_action("a_" + std::to_string(i)));
  check(contains(inp::validate_map(huge),
                 "InputActionCountInvalid"),
        "action cap named");
}

void test_input_rebind_and_removal() {
  inp::InputMap map = sample_map();
  check(inp::rebind(&map, "jump", "Space", "KeyJ").empty() &&
            map.actions_for_key("KeyJ").size() == 1 &&
            map.actions_for_key("Space").empty(),
        "rebind lands");
  const inp::InputMap snapshot = map;
  const std::string conflict =
      inp::rebind(&map, "jump", "KeyJ", "Enter");
  check(contains(conflict, "InputKeyConflict") &&
            map == snapshot,
        "rebind into conflict refused, old key kept");
  check(contains(inp::rebind(&map, "jump", "Space", "KeyK"),
                 "InputBindingUnknown") &&
            map == snapshot,
        "rebind unknown binding named, untouched");
  check(contains(inp::remove_action(&map, "jump"),
                 "InputActionInUse") &&
            map == snapshot,
        "remove bound action named, untouched");
  check(inp::remove_binding(&map, "jump", "KeyJ").empty() &&
            inp::remove_action(&map, "jump").empty() &&
            map.find_action("jump") == nullptr,
        "remove binding then action");
  check(contains(inp::remove_action(&map, "jump"),
                 "InputActionUnknown") &&
            contains(inp::remove_binding(&map, "jump", "KeyJ"),
                     "InputBindingUnknown"),
        "remove unknown named");
  // Update refusal leaves the document untouched.
  const inp::InputMap before = map;
  inp::InputAction broken = axis_action("move_x");
  broken.sensitivity = -1.0;
  check(contains(inp::update_action(&map, broken),
                 "InputSensitivityOutOfRange") &&
            map == before,
        "invalid action update refused, untouched");
  inp::InputAction tuned = axis_action("move_x");
  tuned.sensitivity = 1.5;
  tuned.invert = true;
  check(inp::update_action(&map, tuned).empty() &&
            map.find_action("move_x")->invert,
        "action update lands");
  check(contains(inp::describe_map(map), "NOT_VERIFIED") &&
            contains(inp::describe_map(map), "conflicts=0"),
        "input describe carries NOT_VERIFIED");
}

void test_axis_shaping() {
  inp::InputAction action = axis_action("move_x");  // dz 0.2
  check(near(inp::apply_axis(action, 0.0), 0.0) &&
            near(inp::apply_axis(action, 0.2), 0.0) &&
            near(inp::apply_axis(action, -0.1), 0.0),
        "inside deadzone is zero");
  check(near(inp::apply_axis(action, 0.6), 0.5) &&
            near(inp::apply_axis(action, -0.6), -0.5) &&
            near(inp::apply_axis(action, 1.0), 1.0),
        "deadzone rescaled to full range");
  check(near(inp::apply_axis(action, 5.0), 1.0),
        "raw over range clamped");
  action.sensitivity = 0.5;
  check(near(inp::apply_axis(action, 1.0), 0.5),
        "sensitivity scales output");
  action.sensitivity = 2.0;
  action.invert = true;
  check(near(inp::apply_axis(action, -1.0), 1.0) &&
            near(inp::apply_axis(action, 0.6), -1.0),
        "invert flips, sensitivity clamps");
  action.deadzone = 0.0;
  action.sensitivity = 1.0;
  action.invert = false;
  check(near(inp::apply_axis(action, 0.25), 0.25),
        "zero deadzone passes through");
  check(std::isnan(inp::apply_axis(button_action("jump"), 0.5)),
        "button axis shaping is NaN sentinel");
  check(std::isnan(inp::apply_axis(action, kNan)),
        "non-finite raw is NaN sentinel");
}

void test_input_serialization() {
  inp::InputMap map = sample_map();
  // Precise doubles must survive the round trip exactly.
  inp::InputAction precise = axis_action("look_x");
  precise.deadzone = 0.123456789012345;
  precise.sensitivity = 1.987654321098765;
  precise.invert = true;
  check(inp::add_action(&map, precise).empty(), "add precise");
  inp::KeyBinding mouse = binding("look_x", "MouseX", true);
  mouse.scale = -0.3333333333333333;
  check(inp::add_binding(&map, mouse).empty(), "bind precise");
  const inp::SaveResult saved = inp::save_to_text(map);
  check(saved.ok() &&
            contains(saved.text, "shuttleforge-input-map") &&
            contains(saved.text, "version=1"),
        "save current version");
  const inp::LoadResult loaded = inp::load_from_text(saved.text);
  check(loaded.ok() && loaded.map == map,
        "round trip map identical (exact doubles)");
  const inp::SaveResult resaved = inp::save_to_text(loaded.map);
  check(resaved.ok() && resaved.text == saved.text,
        "round trip serialization byte-identical");
  inp::InputMap empty;
  const inp::LoadResult empty_loaded =
      inp::load_from_text(inp::save_to_text(empty).text);
  check(empty_loaded.ok() && empty_loaded.map == empty,
        "empty map round trip");
  // Saving an invalid map is refused by name.
  inp::InputMap invalid;
  invalid.actions = {button_action("jump"),
                     button_action("confirm")};
  invalid.bindings = {binding("jump", "Space"),
                      binding("confirm", "Space")};
  check(contains(inp::save_to_text(invalid).error,
                 "InputKeyConflict"),
        "save refuses conflicting map");
  // Parse refusals.
  check(contains(inp::load_from_text("").error,
                 "InputMapHeaderInvalid"),
        "empty text named");
  check(contains(inp::load_from_text("hello\nversion=1\nend\n")
                     .error,
                 "InputMapHeaderInvalid"),
        "bad header named");
  check(contains(inp::load_from_text(
                     "shuttleforge-input-map\nend\n")
                     .error,
                 "InputMapVersionMissing"),
        "version line missing named");
  check(contains(inp::load_from_text(
                     "shuttleforge-input-map\nversion=one\nend\n")
                     .error,
                 "InputMapVersionInvalid"),
        "non-numeric version named");
  check(contains(inp::load_from_text(
                     "shuttleforge-input-map\nversion=2\nend\n")
                     .error,
                 "InputMapVersionUnsupported"),
        "future version named");
  check(contains(inp::load_from_text(
                     "shuttleforge-input-map\nversion=1\n")
                     .error,
                 "InputMapTruncated"),
        "missing end named");
  check(contains(inp::load_from_text(
                     "shuttleforge-input-map\nversion=1\n"
                     "widget a size=1\nend\n")
                     .error,
                 "InputMapParseInvalid"),
        "unknown record named");
  check(contains(inp::load_from_text(
                     "shuttleforge-input-map\nversion=1\n"
                     "action jump kind=toggle deadzone=0.1 "
                     "sensitivity=1 invert=0\nend\n")
                     .error,
                 "InputMapParseInvalid"),
        "unknown action kind named");
  check(contains(inp::load_from_text(
                     "shuttleforge-input-map\nversion=1\n"
                     "action jump kind=button deadzone=0.1 "
                     "sensitivity=1 invert=2\nend\n")
                     .error,
                 "InputMapParseInvalid"),
        "invert not 0/1 named");
  check(contains(inp::load_from_text(
                     "shuttleforge-input-map\nversion=1\n"
                     "action jump kind=button deadzone=wide "
                     "sensitivity=1 invert=0\nend\n")
                     .error,
                 "InputMapParseInvalid"),
        "non-numeric deadzone named");
  check(contains(inp::load_from_text(
                     "shuttleforge-input-map\nversion=1\nend\n"
                     "action jump kind=button deadzone=0.1 "
                     "sensitivity=1 invert=0\n")
                     .error,
                 "InputMapParseInvalid"),
        "content after end named");
  // Semantic refusals apply to loaded text, no partial map.
  const inp::LoadResult dangling = inp::load_from_text(
      "shuttleforge-input-map\nversion=1\n"
      "binding action=ghost key=Space scale=1 shared=0\nend\n");
  check(contains(dangling.error, "InputBindingActionDangling") &&
            dangling.map.actions.empty() &&
            dangling.map.bindings.empty(),
        "load dangling binding named, no partial map");
  const inp::LoadResult conflict = inp::load_from_text(
      "shuttleforge-input-map\nversion=1\n"
      "action jump kind=button deadzone=0.1 sensitivity=1 "
      "invert=0\n"
      "action confirm kind=button deadzone=0.1 sensitivity=1 "
      "invert=0\n"
      "binding action=jump key=Space scale=1 shared=0\n"
      "binding action=confirm key=Space scale=1 shared=0\n"
      "end\n");
  check(contains(conflict.error, "InputKeyConflict") &&
            conflict.map.actions.empty(),
        "load key conflict named, no partial map");
  const inp::LoadResult shared = inp::load_from_text(
      "shuttleforge-input-map\nversion=1\n"
      "action jump kind=button deadzone=0.1 sensitivity=1 "
      "invert=0\n"
      "action confirm kind=button deadzone=0.1 sensitivity=1 "
      "invert=0\n"
      "binding action=jump key=Space scale=1 shared=1\n"
      "binding action=confirm key=Space scale=1 shared=1\n"
      "end\n");
  check(shared.ok() && shared.map.bindings.size() == 2,
        "load shared key accepted");
}

}  // namespace

int main() {
  test_collider_validation();
  test_collider_material_and_layers();
  test_body_validation();
  test_physics_panel_transactions();
  test_collider_volume();
  test_bus_validation();
  test_bus_tree();
  test_bus_audibility_and_gain();
  test_source_validation();
  test_audio_panel_sources_and_voices();
  test_attenuation();
  test_action_and_binding_validation();
  test_input_map_transactions_and_conflicts();
  test_input_rebind_and_removal();
  test_axis_shaping();
  test_input_serialization();
  std::printf("editor60 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
