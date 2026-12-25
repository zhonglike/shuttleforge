// WF-M7 batch 3: UI ledger/benchmark (Q5), template
// infrastructure (Q1/Q11/Q12), animation (Q13), audio
// minimal set interface (Q14). Headless; Win32 visible
// window and real audio device NOT VERIFIED.

#include "catch_amalgamated.hpp"

#include <cmath>
#include <vector>

#include "weftforge/framework/animation.h"
#include "weftforge/framework/audio.h"
#include "weftforge/framework/template_infra.h"
#include "weftforge/framework/ui_ledger.h"

namespace fw = wf::framework;

TEST_CASE("ui ledger: categories, percentiles, named over-limit",
          "[framework][m7][ui-ledger]") {
  fw::UiLedger ledger;
  for (int frame = 0; frame < 100; ++frame) {
    std::array<double, fw::kUiCostCategoryCount> costs{};
    costs[0] = 1000.0 + frame;  // layout grows
    costs[1] = 500.0;
    ledger.record_frame(costs, /*limit_ns=*/1050.0);
  }
  REQUIRE(ledger.frames() == 100);
  REQUIRE(ledger.stats(fw::UiCostCategory::Layout).samples == 100);
  REQUIRE(ledger.percentile_ns(fw::UiCostCategory::Layout, 50) ==
          Catch::Approx(1049.5));
  REQUIRE(ledger.percentile_ns(fw::UiCostCategory::Layout, 95) >
          ledger.percentile_ns(fw::UiCostCategory::Layout, 50));
  // Frames 51..99 exceed the observational limit (49).
  REQUIRE(ledger.over_limit_count(fw::UiCostCategory::Layout) == 49);
  REQUIRE(ledger.over_limit_count(fw::UiCostCategory::Material) == 0);
  REQUIRE(!ledger.over_limit_events().empty());
  REQUIRE(ledger.over_limit_events().front().name ==
          "ui_layout_ns>observational_limit");
  REQUIRE(ledger.summary_text().find("budget=NOT_SET") != std::string::npos);
}

TEST_CASE("ui benchmark scenes: real headless capture, no budget gate",
          "[framework][m7][ui-ledger]") {
  const auto scenes = fw::ui_benchmark_scenes();
  REQUIRE(scenes.size() == 3);
  for (const fw::UiBenchmarkScene& scene : scenes) {
    auto ledger = fw::run_ui_benchmark(scene);
    REQUIRE(ledger.ok());
    REQUIRE(ledger.value().frames() == scene.frames);
    REQUIRE(ledger.value().stats(fw::UiCostCategory::Layout).total_ns > 0);
    REQUIRE(ledger.value().stats(fw::UiCostCategory::Navigation).samples ==
            scene.frames);
    // Collect-only: no observational limit, no over-limit.
    REQUIRE(ledger.value().over_limit_events().empty());
  }
  REQUIRE(!fw::run_ui_benchmark({"bad", 0, 10}).ok());
}

namespace {
fw::RegisteredTemplate make_template(const std::string& name,
                                     fw::TemplateClass cls,
                                     const std::string& content) {
  fw::RegisteredTemplate entry;
  entry.manifest.name = name;
  entry.manifest.template_class = cls;
  entry.manifest.depth_tier = fw::adjudicated_depth_tier(cls);
  entry.manifest.entry_scene = "scenes/main.wfscene";
  entry.manifest.save_schema_version = 1;
  entry.manifest.requirements = {{fw::SharedInterface::Assets, {1, 0}},
                                 {fw::SharedInterface::Save, {1, 0}}};
  entry.copy.content_hash = fw::content_hash_hex(content);
  return entry;
}
}  // namespace

TEST_CASE("template infra: Q1 tiers, Q12 design depth, Q11 copy records",
          "[framework][m7][template]") {
  REQUIRE(fw::is_deep_template_class(fw::TemplateClass::GalVn));
  REQUIRE(fw::is_deep_template_class(fw::TemplateClass::FpsTps));
  REQUIRE(fw::is_deep_template_class(fw::TemplateClass::Full3d));
  REQUIRE(!fw::is_deep_template_class(fw::TemplateClass::Racing));
  REQUIRE(fw::adjudicated_depth_tier(fw::TemplateClass::Racing) ==
          fw::TemplateDepthTier::Standard);
  REQUIRE(fw::design_template_depth(fw::DesignTemplate::Anime) ==
          fw::TemplateDepthTier::Deep);
  REQUIRE(fw::design_template_depth(fw::DesignTemplate::Horror) ==
          fw::TemplateDepthTier::Standard);
  REQUIRE(fw::parse_design_template("sci_fi").ok());
  REQUIRE(!fw::parse_design_template("cyberpunk").ok());

  fw::TemplateRegistry registry;
  std::string duplicate_of;
  REQUIRE(registry
              .register_template(make_template("fps_a", fw::TemplateClass::FpsTps,
                                               "content-a"),
                                 &duplicate_of)
              .ok());
  REQUIRE(duplicate_of.empty());
  // Same content, different name: duplicate reported, named.
  fw::RegisteredTemplate copy_b =
      make_template("fps_b", fw::TemplateClass::FpsTps, "content-a");
  copy_b.copy.source_template = "fps_a";  // Q11 copy record
  REQUIRE(registry.register_template(copy_b, &duplicate_of).ok());
  REQUIRE(duplicate_of == "fps_a");
  // Duplicate name rejected.
  REQUIRE(!registry
               .register_template(make_template("fps_a", fw::TemplateClass::FpsTps,
                                                "other"),
                                  &duplicate_of)
               .ok());
  // Tier contradicting Q1 rejected (deep class as standard).
  fw::RegisteredTemplate wrong =
      make_template("gal_x", fw::TemplateClass::GalVn, "c");
  wrong.manifest.depth_tier = fw::TemplateDepthTier::Standard;
  REQUIRE(!registry.register_template(wrong, &duplicate_of).ok());
  // Missing content hash rejected (Q11 record mandatory).
  fw::RegisteredTemplate no_hash =
      make_template("gal_y", fw::TemplateClass::GalVn, "c");
  no_hash.copy.content_hash.clear();
  REQUIRE(!registry.register_template(no_hash, &duplicate_of).ok());
  // Migration id stable for same source+hash.
  REQUIRE(fw::make_migration_id("fps_a", "abc") ==
          fw::make_migration_id("fps_a", "abc"));
  REQUIRE(fw::make_migration_id("fps_a", "abc") !=
          fw::make_migration_id("fps_b", "abc"));
  REQUIRE(registry.coverage_text().find("design anime") != std::string::npos);
}

TEST_CASE("template infra: five-loop gate, tier never exempts",
          "[framework][m7][template]") {
  fw::TemplateRegistry registry;
  std::string dup;
  fw::RegisteredTemplate entry =
      make_template("basic_racer", fw::TemplateClass::Racing, "r");
  entry.manifest.depth_tier = fw::TemplateDepthTier::Basic;  // explicit basic
  entry.loops.playable = true;
  entry.loops.editable = true;
  REQUIRE(registry.register_template(entry, &dup).ok());
  auto check = registry.check_deliverable("basic_racer");
  REQUIRE(!check.ok());
  REQUIRE(check.error().message.find("save") != std::string::npos);
  REQUIRE(!registry.check_deliverable("nope").ok());
}

namespace {
fw::Skeleton make_skeleton() {
  fw::Skeleton skeleton;
  skeleton.joint_names = {"root", "spine", "arm"};
  skeleton.parents = {-1, 0, 1};
  skeleton.bind_pose = {fw::JointPose{}, fw::JointPose{}, fw::JointPose{}};
  skeleton.bind_pose[1].translation = {0, 1, 0};
  skeleton.bind_pose[2].translation = {0.5f, 1.4f, 0};
  return skeleton;
}
fw::AnimClip make_clip(const std::string& name, float arm_x, bool loop = true) {
  fw::AnimClip clip;
  clip.name = name;
  clip.duration_s = 1.0f;
  clip.loop = loop;
  fw::AnimTrack track;
  track.joint = 2;
  fw::JointPose start;
  start.translation = {0.5f, 1.4f, 0};
  fw::JointPose end = start;
  end.translation.x = arm_x;
  track.keys = {{0.0f, start}, {1.0f, end}};
  clip.tracks = {track};
  return clip;
}
}  // namespace

TEST_CASE("animation: skeleton/clip validation named rejections",
          "[framework][m7][anim]") {
  fw::Skeleton bad = make_skeleton();
  bad.parents[1] = 2;  // parent after joint
  REQUIRE(!bad.validate().ok());
  fw::Skeleton skeleton = make_skeleton();
  REQUIRE(skeleton.validate().ok());
  REQUIRE(skeleton.joint_index("arm").value() == 2);
  REQUIRE(!skeleton.joint_index("leg").ok());
  fw::AnimClip clip = make_clip("wave", 1.5f);
  REQUIRE(clip.validate(skeleton).ok());
  clip.tracks[0].joint = 9;
  REQUIRE(!clip.validate(skeleton).ok());
}

TEST_CASE("animation: sampling, blending, layers deterministic",
          "[framework][m7][anim]") {
  fw::Skeleton skeleton = make_skeleton();
  std::vector<fw::JointPose> pose;
  REQUIRE(fw::sample_clip(skeleton, make_clip("wave", 1.5f), 0.5f, &pose).ok());
  REQUIRE(pose[2].translation.x == Catch::Approx(1.0f));
  REQUIRE(pose[1].translation.y == Catch::Approx(1.0f));  // bind preserved
  // Loop wrap: t=1.5 == t=0.5 bit-identical.
  std::vector<fw::JointPose> wrapped;
  REQUIRE(fw::sample_clip(skeleton, make_clip("wave", 1.5f), 1.5f, &wrapped)
              .ok());
  REQUIRE(wrapped[2].translation.x == pose[2].translation.x);

  std::vector<fw::JointPose> other;
  REQUIRE(fw::sample_clip(skeleton, make_clip("reach", 2.5f, false), 1.0f, &other)
              .ok());
  std::vector<fw::JointPose> blended;
  REQUIRE(fw::blend_poses(pose, other, 0.5f, &blended).ok());
  REQUIRE(blended[2].translation.x == Catch::Approx(1.75f));
  REQUIRE(!fw::blend_poses(pose, {}, 0.5f, &blended).ok());

  // Additive layer masked to arm only.
  fw::AnimLayer layer;
  layer.mode = fw::AnimLayerMode::Additive;
  layer.weight = 1.0f;
  layer.joint_mask = {false, false, true};
  std::vector<fw::JointPose> base = skeleton.bind_pose;
  REQUIRE(fw::apply_layer(skeleton, layer, other, &base).ok());
  REQUIRE(base[2].translation.x == Catch::Approx(0.5f + (2.5f - 0.5f)));
  REQUIRE(base[1].translation.y == Catch::Approx(1.0f));  // masked out
}

TEST_CASE("animation: state machine crossfade on named condition",
          "[framework][m7][anim]") {
  fw::Skeleton skeleton = make_skeleton();
  fw::AnimStateMachine machine;
  REQUIRE(machine.add_state("idle", make_clip("idle", 0.5f)).ok());
  REQUIRE(machine.add_state("wave", make_clip("wave", 1.5f)).ok());
  REQUIRE(!machine.add_state("idle", make_clip("idle", 0.5f)).ok());
  REQUIRE(machine
              .add_transition({"idle", "wave", "greet", 0.2f})
              .ok());
  REQUIRE(!machine.add_transition({"idle", "jump", "greet", 0.2f}).ok());
  REQUIRE(machine.set_initial("idle").ok());
  std::vector<fw::JointPose> pose;
  auto state = machine.update(skeleton, 0.1f, &pose);
  REQUIRE(state.ok());
  REQUIRE(state.value() == "idle");
  machine.set_condition("greet", true);
  state = machine.update(skeleton, 0.1f, &pose);
  REQUIRE(state.value() == "wave");
  REQUIRE(machine.transitioning());
  state = machine.update(skeleton, 0.2f, &pose);
  REQUIRE(state.value() == "wave");
  REQUIRE(!machine.transitioning());
}

TEST_CASE("audio: buses, voices, spatial, render, null backend",
          "[framework][m7][audio]") {
  fw::AudioClipData clip;
  clip.format = {48000, 1};
  clip.samples.assign(480, 0.5f);
  REQUIRE(clip.validate().ok());
  fw::AudioMixer mixer;
  REQUIRE(mixer.add_bus({"master", 1.0f, false, false}).ok());
  REQUIRE(mixer.add_bus({"sfx", 0.5f, false, false}).ok());
  REQUIRE(!mixer.add_bus({"sfx", 1.0f, false, false}).ok());
  fw::AudioVoice voice;
  voice.id = "beep";
  voice.bus = "sfx";
  voice.clip = &clip;
  REQUIRE(mixer.add_voice(voice).ok());
  fw::AudioVoice bad = voice;
  bad.id = "bad";
  bad.bus = "nope";
  REQUIRE(!mixer.add_voice(bad).ok());

  std::vector<float> out(480 * 2, 0.0f);
  REQUIRE(mixer.play("beep").ok());
  auto rendered = mixer.render(out.data(), 480, 48000);
  REQUIRE(rendered.ok());
  REQUIRE(out[0] == Catch::Approx(0.25f));  // 0.5 sample * 0.5 bus gain
  REQUIRE(mixer.find_voice("beep")->state == fw::VoiceState::Playing);
  rendered = mixer.render(out.data(), 10, 48000);  // exhausts clip
  REQUIRE(mixer.find_voice("beep")->state == fw::VoiceState::Stopped);
  REQUIRE(mixer.play("beep").ok());
  REQUIRE(!mixer.render(out.data(), 10, 44100).ok());  // rate mismatch named
  REQUIRE(mixer.stop("beep").ok());

  // Muted bus renders silence but advances position.
  REQUIRE(mixer.set_bus_muted("sfx", true).ok());
  REQUIRE(mixer.play("beep").ok());
  std::vector<float> silent(100 * 2, 0.0f);
  REQUIRE(mixer.render(silent.data(), 100, 48000).ok());
  REQUIRE(silent[0] == 0.0f);
  REQUIRE(mixer.find_voice("beep")->position_frames == 100);

  // Spatial math.
  fw::SpatialParams spatial;
  spatial.distance_m = 2.0f;
  REQUIRE(fw::spatial_attenuation(spatial) == Catch::Approx(0.5f));
  spatial.distance_m = 100.0f;
  REQUIRE(fw::spatial_attenuation(spatial) == 0.0f);
  float left = 0, right = 0;
  fw::stereo_pan_gains(-1.0f, &left, &right);
  REQUIRE(left == Catch::Approx(1.0f));
  REQUIRE(right == Catch::Approx(0.0f).margin(1e-6));

  // Streaming underrun accounting is named, never silent.
  fw::AudioStreamSource stream;
  stream.uri = "music/theme.ogg";
  REQUIRE(stream.validate().ok());
  stream.produce(1000);
  REQUIRE(stream.consume(600) == 600);
  REQUIRE(stream.consume(600) == 400);
  REQUIRE(stream.underrun_frames == 200);

  fw::NullAudioBackend backend;
  REQUIRE(!backend.submit(out.data(), 10).ok());  // not open
  REQUIRE(backend.open({48000, 2}).ok());
  REQUIRE(backend.submit(out.data(), 480).ok());
  REQUIRE(backend.submitted_frames() == 480);
  REQUIRE(backend.peak_level() > 0);
  backend.close();
}
