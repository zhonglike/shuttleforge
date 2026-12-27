// 140th cut B group: particle preview timeline
// (editor_particle140.h) on the 57th-cut
// particle panel, mounted as a section of the
// existing Niagara System panel (panels77
// draw_particle_panel). Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114;
//   - time mapping by loop mode (once clamps +
//     finished, loop wraps with cycle, pingpong
//     reflects with direction) and named
//     refusals leaving the output untouched;
//   - transactional edits (duration, loop mode,
//     seed direct/text/next, scrub, tick dt)
//     with named refusals leaving the timeline
//     byte-identical;
//   - deterministic re-simulation: scrub away
//     and back reproduces the identical particle
//     vector and state hash; same seed + same
//     effective time = same hash across loop /
//     pingpong positions; seed, time and emitter
//     parameter changes change the hash;
//   - playback tick (paused no-op, once stops
//     and play restarts, loop/pingpong advance
//     through the mapping);
//   - panels77 path: legacy ParticleState
//     mirrors adopted and rewritten, playing
//     advances the playhead, section probe and
//     sample hash match a direct sample140;
//   - headless Niagara System panel frames (the
//     real draw_particle_panel with the section
//     inside) CPU-rasterized to PNG evidence.
// Fixture names are neutral placeholders; no
// owner physical location appears in evidence.
// Honest gaps: software_preview only, no
// timeline persistence (NOT_DONE), no keyframed
// emitter parameters; real window / real click
// / GPU particles NOT_VERIFIED (injected ImGui
// IO + CPU rasterisation only). A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, the
// editor core document sources and vendored
// ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor140.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance140-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_panels77.h"
#include "weftforge/editor/editor_particle140.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/ui_context.h"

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

namespace p140 = wf::editor::particle140;
namespace par = wf::editor::particles57;
namespace p77 = wf::editor::panels77;
namespace rc = wf::editor::recent118;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

par::ParticlePanel make_panel(double rate = 60.0,
                              double lifetime = 2.0) {
  par::ParticlePanel panel;
  par::EmitterParams params = panel.params();
  params.emission_rate = rate;
  params.lifetime_s = lifetime;
  params.speed = 5.0;
  params.gravity = -9.8;
  check(panel.set_params(params).empty(), "panel params set");
  return panel;
}

p140::Sample140 sample_of(const par::ParticlePanel& panel,
                          const p140::TimelineState140& state,
                          const char* what) {
  p140::Sample140 sample;
  const std::string error = p140::sample140(&panel, state, &sample);
  check(error.empty() && sample.ok(), what);
  return sample;
}

void test_verdict_and_mapping() {
  check(!p140::kRealWindowVerified &&
            !p140::kRealClickVerified && !p140::kGpuVerified &&
            !p140::kRegisteredAsPanel &&
            p140::kEmbeddedInParticle &&
            p140::kEditorAppMounted &&
            p140::kAppPanelCount140 == 68 &&
            !p140::kA3Authorized && !p140::kBeyondUeClaimed,
        "140 verdict flags");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");

  p140::MappedTime140 mapped;
  // Once: inside, at, and past the duration.
  check(p140::map_time140(p140::LoopMode140::Once, 4.0, 1.5,
                          &mapped)
                .empty() &&
            mapped.effective_s == 1.5 && !mapped.finished &&
            mapped.cycle == 0 && mapped.direction == 1,
        "once inside duration");
  check(p140::map_time140(p140::LoopMode140::Once, 4.0, 4.0,
                          &mapped)
                .empty() &&
            mapped.effective_s == 4.0 && mapped.finished,
        "once at duration finished");
  check(p140::map_time140(p140::LoopMode140::Once, 4.0, 9.25,
                          &mapped)
                .empty() &&
            mapped.effective_s == 4.0 && mapped.finished,
        "once past duration clamps");
  // Loop: wraps by whole cycles, exact multiple
  // lands on zero of the next cycle.
  check(p140::map_time140(p140::LoopMode140::Loop, 4.0, 9.5,
                          &mapped)
                .empty() &&
            mapped.effective_s == 1.5 && mapped.cycle == 2 &&
            !mapped.finished,
        "loop wraps with cycle");
  check(p140::map_time140(p140::LoopMode140::Loop, 4.0, 8.0,
                          &mapped)
                .empty() &&
            mapped.effective_s == 0.0 && mapped.cycle == 2,
        "loop exact multiple");
  check(p140::map_time140(p140::LoopMode140::Loop, 4.0, 0.0,
                          &mapped)
                .empty() &&
            mapped.effective_s == 0.0 && mapped.cycle == 0,
        "loop zero");
  // Pingpong: forward leg, peak, reverse leg,
  // second period.
  check(p140::map_time140(p140::LoopMode140::PingPong, 4.0,
                          3.0, &mapped)
                .empty() &&
            mapped.effective_s == 3.0 &&
            mapped.direction == 1 && mapped.cycle == 0,
        "pingpong forward leg");
  check(p140::map_time140(p140::LoopMode140::PingPong, 4.0,
                          4.0, &mapped)
                .empty() &&
            mapped.effective_s == 4.0 &&
            mapped.direction == 1,
        "pingpong peak");
  check(p140::map_time140(p140::LoopMode140::PingPong, 4.0,
                          5.5, &mapped)
                .empty() &&
            mapped.effective_s == 2.5 &&
            mapped.direction == -1 && mapped.cycle == 0,
        "pingpong reverse leg");
  check(p140::map_time140(p140::LoopMode140::PingPong, 4.0,
                          8.0, &mapped)
                .empty() &&
            mapped.effective_s == 0.0 && mapped.cycle == 1 &&
            mapped.direction == 1,
        "pingpong period boundary");
  check(p140::map_time140(p140::LoopMode140::PingPong, 4.0,
                          13.5, &mapped)
                .empty() &&
            mapped.effective_s == 2.5 &&
            mapped.direction == -1 && mapped.cycle == 1,
        "pingpong second period reverse");

  // Named refusals leave the output untouched.
  const p140::MappedTime140 before = mapped;
  check(contains(p140::map_time140(p140::LoopMode140::Loop,
                                   0.05, 1.0, &mapped),
                 "DurationOutOfRange") &&
            mapped == before,
        "short duration refused, out untouched");
  check(contains(p140::map_time140(p140::LoopMode140::Loop,
                                   61.0, 1.0, &mapped),
                 "DurationOutOfRange") &&
            mapped == before,
        "long duration refused");
  check(contains(p140::map_time140(
                     p140::LoopMode140::Loop, 4.0,
                     std::numeric_limits<double>::quiet_NaN(),
                     &mapped),
                 "RawTimeOutOfRange") &&
            mapped == before,
        "NaN raw refused");
  check(contains(p140::map_time140(p140::LoopMode140::Loop,
                                   4.0, -0.5, &mapped),
                 "RawTimeOutOfRange") &&
            mapped == before,
        "negative raw refused");
  check(contains(p140::map_time140(
                     static_cast<p140::LoopMode140>(7), 4.0,
                     1.0, &mapped),
                 "LoopModeInvalid") &&
            mapped == before,
        "invalid mode refused");
  check(contains(p140::map_time140(p140::LoopMode140::Loop,
                                   4.0, 1.0, nullptr),
                 "NullTarget"),
        "null map out refused");
  check(near(p140::tick_step140(4.0), 0.5) &&
            near(p140::tick_step140(60.0), 10.0) &&
            near(p140::tick_step140(0.1), 0.1),
        "tick steps");
}

void test_transactional_edits() {
  p140::TimelineState140 state;
  check(state.duration_s == p140::kDefaultDurationS140 &&
            state.loop_mode == p140::LoopMode140::Loop &&
            state.seed == 1 && !state.playing,
        "default timeline");
  check(p140::validate_state140(state).empty(),
        "default state valid");

  const auto refused = [&state](const std::string& error,
                                const char* needle,
                                const char* what) {
    check(contains(error, needle), what);
  };
  p140::TimelineState140 before = state;
  refused(p140::set_duration140(&state, 0.0),
          "DurationOutOfRange", "zero duration refused");
  check(state == before, "duration refusal untouched");
  refused(p140::set_duration140(
              &state,
              std::numeric_limits<double>::infinity()),
          "DurationOutOfRange", "infinite duration refused");
  check(state == before, "infinite refusal untouched");
  check(p140::set_duration140(&state, 6.0).empty() &&
            state.duration_s == 6.0 && state.revision == 1,
        "duration set");
  check(p140::set_duration140(&state, 6.0).empty() &&
            state.revision == 1,
        "same duration no-op");

  before = state;
  refused(p140::set_loop_mode140(
              &state, static_cast<p140::LoopMode140>(-1)),
          "LoopModeInvalid", "invalid mode set refused");
  check(state == before, "mode refusal untouched");
  check(p140::set_loop_mode140(&state,
                               p140::LoopMode140::PingPong)
                .empty() &&
            state.loop_mode == p140::LoopMode140::PingPong,
        "mode set");
  p140::LoopMode140 parsed = p140::LoopMode140::Loop;
  check(p140::parse_loop_mode140("once", &parsed).empty() &&
            parsed == p140::LoopMode140::Once &&
            p140::parse_loop_mode140("pingpong", &parsed)
                    .empty() &&
            parsed == p140::LoopMode140::PingPong,
        "mode names parse");
  check(contains(p140::parse_loop_mode140("bounce", &parsed),
                 "LoopModeUnknown") &&
            parsed == p140::LoopMode140::PingPong,
        "unknown mode name refused, out untouched");

  // Seed: direct (0 valid), text decimal/hex,
  // strict refusals, deterministic next.
  check(p140::set_seed140(&state, 0).empty() &&
            state.seed == 0 && state.seed_changes == 1,
        "seed zero valid");
  check(p140::set_seed_text140(&state, "12345").empty() &&
            state.seed == 12345,
        "seed decimal text");
  check(p140::set_seed_text140(&state, "0xDEADbeef").empty() &&
            state.seed == 0xDEADbeefULL,
        "seed hex text");
  check(p140::set_seed_text140(&state,
                               "18446744073709551615")
                .empty() &&
            state.seed == UINT64_MAX,
        "seed max text");
  before = state;
  for (const char* bad :
       {"", "-1", "+1", " 12", "12 ", "12a", "0x", "0xZZ",
        "18446744073709551616", "0x10000000000000000"}) {
    const std::string error =
        p140::set_seed_text140(&state, bad);
    check(!error.empty() && contains(error, "SeedText") &&
              state == before,
          "bad seed text refused, untouched");
  }
  check(contains(p140::set_seed_text140(&state, ""),
                 "SeedTextEmpty"),
        "empty seed named");
  check(contains(p140::set_seed_text140(
                     &state, "18446744073709551616"),
                 "SeedTextOverflow"),
        "overflow seed named");
  p140::TimelineState140 twin = state;
  check(p140::next_seed140(&state).empty() &&
            p140::next_seed140(&twin).empty() &&
            state.seed == twin.seed &&
            state.seed != UINT64_MAX,
        "next seed deterministic");
  check(p140::set_seed140(&state, state.seed).empty() &&
            state.seed_changes == twin.seed_changes,
        "same seed no-op");

  // Scrub range is one duration.
  before = state;
  refused(p140::scrub_to140(&state, 6.5), "ScrubOutOfRange",
          "scrub past duration refused");
  check(state == before, "scrub refusal untouched");
  refused(p140::scrub_to140(&state, -0.1), "ScrubOutOfRange",
          "negative scrub refused");
  refused(p140::scrub_fraction140(&state, 1.5),
          "ScrubFractionOutOfRange", "fraction refused");
  check(state == before, "fraction refusal untouched");
  check(p140::scrub_fraction140(&state, 0.25).empty() &&
            near(state.raw_time_s, 1.5) && state.scrubs == 1,
        "scrub fraction");
  check(p140::scrub_to140(&state, 6.0).empty() &&
            state.raw_time_s == 6.0,
        "scrub to duration edge");
  check(p140::restart140(&state).empty() &&
            state.raw_time_s == 0.0,
        "restart zeroes playhead");
  check(contains(p140::scrub_to140(nullptr, 1.0),
                 "NullTarget"),
        "null scrub refused");
  check(contains(p140::set_seed140(nullptr, 3), "NullTarget"),
        "null seed refused");

  // Shrinking duration keeps the raw playhead;
  // the mapping handles it.
  check(p140::scrub_to140(&state, 5.0).empty(), "scrub 5");
  check(p140::set_duration140(&state, 1.5).empty() &&
            state.raw_time_s == 5.0,
        "duration shrink keeps raw");
  check(near(p140::mapped140(state).effective_s, 1.0) &&
            p140::mapped140(state).direction == -1,
        "pingpong mapping after shrink");
}

void test_deterministic_resim() {
  const par::ParticlePanel panel = make_panel();
  p140::TimelineState140 state;
  check(p140::set_seed140(&state, 42).empty(), "seed 42");
  check(p140::scrub_to140(&state, 2.5).empty(), "scrub 2.5");
  const p140::Sample140 first =
      sample_of(panel, state, "sample at 2.5");
  check(first.frame.particle_count == 120 &&
            first.frame.label == "software_preview" &&
            !first.frame.real_gpu &&
            first.hash_hex.size() == 16,
        "sample frame shape");
  // Scrub away and back: identical re-simulation.
  check(p140::scrub_to140(&state, 0.3).empty(), "scrub away");
  const p140::Sample140 away =
      sample_of(panel, state, "sample at 0.3");
  check(away.state_hash != first.state_hash,
        "different time different hash");
  check(p140::scrub_to140(&state, 2.5).empty(), "scrub back");
  const p140::Sample140 back =
      sample_of(panel, state, "sample back at 2.5");
  check(back.state_hash == first.state_hash &&
            back.frame.particles == first.frame.particles,
        "scrub back identical particles and hash");
  // Re-sample without moving: identical again.
  const p140::Sample140 again =
      sample_of(panel, state, "sample again");
  check(again.state_hash == first.state_hash &&
            again.frame.particles == first.frame.particles,
        "same seed same time same hash");

  // Seed change changes particles and hash;
  // restoring the seed restores both.
  check(p140::set_seed140(&state, 43).empty(), "seed 43");
  const p140::Sample140 reseeded =
      sample_of(panel, state, "sample seed 43");
  check(reseeded.state_hash != first.state_hash &&
            !(reseeded.frame.particles ==
              first.frame.particles),
        "seed change changes frame and hash");
  check(p140::set_seed140(&state, 42).empty(), "seed back");
  check(sample_of(panel, state, "sample seed restored")
                .state_hash == first.state_hash,
        "seed restore restores hash");

  // Loop position mapping to the same effective
  // time hashes equal (cycle reported apart).
  p140::TimelineState140 looped = state;
  looped.raw_time_s = 2.5 + 3.0 * looped.duration_s;
  const p140::Sample140 loop_sample =
      sample_of(panel, looped, "loop sample");
  check(loop_sample.mapped.cycle == 3 &&
            near(loop_sample.mapped.effective_s, 2.5) &&
            loop_sample.state_hash == first.state_hash &&
            loop_sample.frame.particles ==
                first.frame.particles,
        "loop equivalent position same hash");
  // Pingpong reverse leg mapping to 2.5 of a 4s
  // duration: raw 5.5, direction reverse, same
  // particle state hash.
  p140::TimelineState140 pong = state;
  check(p140::set_loop_mode140(&pong,
                               p140::LoopMode140::PingPong)
            .empty(),
        "pingpong mode");
  pong.raw_time_s = 5.5;
  const p140::Sample140 pong_sample =
      sample_of(panel, pong, "pingpong sample");
  check(pong_sample.mapped.direction == -1 &&
            near(pong_sample.mapped.effective_s, 2.5) &&
            pong_sample.state_hash == first.state_hash,
        "pingpong equivalent position same hash");
  // Once past the end clamps to the duration
  // sample and reports finished.
  p140::TimelineState140 once = state;
  check(p140::set_loop_mode140(&once, p140::LoopMode140::Once)
            .empty() &&
            p140::scrub_to140(&once, once.duration_s).empty(),
        "once at duration");
  const p140::Sample140 once_end =
      sample_of(panel, once, "once end sample");
  once.raw_time_s = once.duration_s + 7.0;
  const p140::Sample140 once_past =
      sample_of(panel, once, "once past sample");
  check(once_past.mapped.finished &&
            once_past.state_hash == once_end.state_hash,
        "once clamp same hash, finished");

  // Emitter parameter change changes the hash at
  // the same seed and time.
  par::ParticlePanel other = make_panel(60.0, 2.0);
  par::EmitterParams params = other.params();
  params.speed = 6.0;
  check(other.set_params(params).empty(), "speed change");
  check(sample_of(other, state, "sample other params")
                .state_hash != first.state_hash,
        "param change changes hash");

  // Zero rate: empty frame, hash still
  // deterministic and seed-sensitive.
  const par::ParticlePanel empty_panel = make_panel(0.0, 2.0);
  const p140::Sample140 empty_a =
      sample_of(empty_panel, state, "empty sample");
  check(empty_a.frame.particle_count == 0 &&
            empty_a.frame.particles.empty(),
        "empty frame honest");
  p140::TimelineState140 reseeded_state = state;
  check(p140::set_seed140(&reseeded_state, 99).empty(),
        "empty reseed");
  check(sample_of(empty_panel, reseeded_state,
                  "empty reseeded")
                .state_hash != empty_a.state_hash,
        "empty hash seed-sensitive");

  // Invalid state refuses by name, out untouched.
  p140::TimelineState140 broken = state;
  broken.duration_s = -1.0;
  p140::Sample140 out = first;
  check(contains(p140::sample140(&panel, broken, &out),
                 "DurationOutOfRange") &&
            out.state_hash == first.state_hash,
        "invalid sample refused, out untouched");
  check(contains(p140::sample140(nullptr, state, &out),
                 "NullTarget"),
        "null panel sample refused");
  check(contains(p140::claim_real_gpu140(),
                 "RealGpuClaimRefused"),
        "gpu claim refused by name");
  const std::string described =
      p140::describe140(state, &first);
  check(contains(described, "mode=loop") &&
            contains(described, "hash=") &&
            contains(described, "registry=68") &&
            contains(described, "gpu=NOT_VERIFIED") &&
            contains(described, "persistence=NOT_DONE"),
        "describe caliber");
}

void test_playback_tick() {
  p140::TimelineState140 state;
  // Paused tick is a no-op success.
  const p140::TimelineState140 before = state;
  check(p140::tick140(&state, 0.5).empty() && state == before,
        "paused tick no-op");
  check(contains(p140::tick140(&state, -1.0),
                 "TickDtOutOfRange") &&
            state == before,
        "negative dt refused untouched");
  check(contains(p140::tick140(&state, 11.0),
                 "TickDtOutOfRange"),
        "huge dt refused");
  check(contains(p140::tick140(
                     &state,
                     std::numeric_limits<double>::quiet_NaN()),
                 "TickDtOutOfRange"),
        "NaN dt refused");

  // Loop playback wraps through the mapping.
  check(p140::set_playing140(&state, true).empty() &&
            state.playing,
        "play");
  check(p140::scrub_to140(&state, 3.9).empty(), "scrub 3.9");
  check(p140::tick140(&state, 0.3).empty() &&
            near(state.raw_time_s, 4.2) &&
            near(p140::mapped140(state).effective_s, 0.2) &&
            p140::mapped140(state).cycle == 1 &&
            state.playing,
        "loop tick wraps");

  // Pingpong playback reflects.
  check(p140::set_loop_mode140(&state,
                               p140::LoopMode140::PingPong)
            .empty() &&
            p140::restart140(&state).empty() &&
            p140::scrub_to140(&state, 3.9).empty(),
        "pingpong setup");
  check(p140::tick140(&state, 0.3).empty() &&
            near(p140::mapped140(state).effective_s, 3.8) &&
            p140::mapped140(state).direction == -1,
        "pingpong tick reflects");

  // Once playback stops at the duration; play
  // again restarts from zero.
  check(p140::set_loop_mode140(&state, p140::LoopMode140::Once)
            .empty() &&
            p140::restart140(&state).empty() &&
            p140::scrub_to140(&state, 3.9).empty(),
        "once setup");
  check(p140::tick140(&state, 0.3).empty() &&
            state.raw_time_s == state.duration_s &&
            !state.playing &&
            p140::mapped140(state).finished,
        "once tick stops finished");
  check(p140::set_playing140(&state, true).empty() &&
            state.playing && state.raw_time_s == 0.0,
        "play after finish restarts");
  check(p140::tick140(&state, 1.0).empty() &&
            near(state.raw_time_s, 1.0) && state.playing,
        "once tick advances");
}

// ---- Headless frames -----------------------------
// The real Niagara System panel
// (draw_particle_panel) with the 140 section
// inside, CPU-rasterized. EditorApp::frame needs
// an RHI device, so this is the real panel
// window, not a captured whole EditorApp frame.

std::vector<std::uint8_t> rasterize(
    const std::uint8_t* atlas_rgba, int atlas_w, int atlas_h,
    const th::Color& bg, int width, int height) {
  std::vector<std::uint8_t> image(
      static_cast<std::size_t>(width) *
          static_cast<std::size_t>(height) * 4,
      255);
  for (std::size_t i = 0; i + 3 < image.size(); i += 4) {
    image[i] = bg.r;
    image[i + 1] = bg.g;
    image[i + 2] = bg.b;
    image[i + 3] = 255;
  }
  const ImDrawData* draw = ImGui::GetDrawData();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "raster draw data present");
  if (draw == nullptr) return image;
  for (int list_index = 0; list_index < draw->CmdListsCount;
       ++list_index) {
    const ImDrawList* list = draw->CmdLists[list_index];
    for (const ImDrawCmd& cmd : list->CmdBuffer) {
      const int clip_x0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.x)));
      const int clip_y0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.y)));
      const int clip_x1 = std::min(
          width, static_cast<int>(std::ceil(cmd.ClipRect.z)));
      const int clip_y1 = std::min(
          height, static_cast<int>(std::ceil(cmd.ClipRect.w)));
      for (unsigned int e = 0; e + 2 < cmd.ElemCount; e += 3) {
        const ImDrawVert& a =
            list->VtxBuffer[list->IdxBuffer[cmd.IdxOffset + e]];
        const ImDrawVert& b = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 1]];
        const ImDrawVert& c = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 2]];
        const float area = (b.pos.x - a.pos.x) *
                               (c.pos.y - a.pos.y) -
                           (b.pos.y - a.pos.y) *
                               (c.pos.x - a.pos.x);
        if (std::fabs(area) < 1e-6f) continue;
        const int x0 = std::max(
            clip_x0,
            static_cast<int>(std::floor(std::min(
                a.pos.x, std::min(b.pos.x, c.pos.x)))));
        const int x1 = std::min(
            clip_x1,
            static_cast<int>(std::ceil(std::max(
                a.pos.x, std::max(b.pos.x, c.pos.x)))));
        const int y0 = std::max(
            clip_y0,
            static_cast<int>(std::floor(std::min(
                a.pos.y, std::min(b.pos.y, c.pos.y)))));
        const int y1 = std::min(
            clip_y1,
            static_cast<int>(std::ceil(std::max(
                a.pos.y, std::max(b.pos.y, c.pos.y)))));
        for (int y = y0; y < y1; ++y) {
          for (int x = x0; x < x1; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;
            const float w0 = ((b.pos.x - px) * (c.pos.y - py) -
                              (b.pos.y - py) * (c.pos.x - px)) /
                             area;
            const float w1 = ((c.pos.x - px) * (a.pos.y - py) -
                              (c.pos.y - py) * (a.pos.x - px)) /
                             area;
            const float w2 = 1.0f - w0 - w1;
            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
            const float u = w0 * a.uv.x + w1 * b.uv.x +
                            w2 * c.uv.x;
            const float v = w0 * a.uv.y + w1 * b.uv.y +
                            w2 * c.uv.y;
            const int tx = std::clamp(
                static_cast<int>(u * static_cast<float>(atlas_w)),
                0, atlas_w - 1);
            const int ty = std::clamp(
                static_cast<int>(v * static_cast<float>(atlas_h)),
                0, atlas_h - 1);
            const std::size_t texel =
                (static_cast<std::size_t>(ty) *
                     static_cast<std::size_t>(atlas_w) +
                 static_cast<std::size_t>(tx)) *
                4;
            const ImDrawVert* verts[3] = {&a, &b, &c};
            const float weights[3] = {w0, w1, w2};
            float src[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            for (int k = 0; k < 3; ++k) {
              const std::uint32_t col = verts[k]->col;
              src[0] += weights[k] *
                        static_cast<float>(col & 0xffu);
              src[1] += weights[k] *
                        static_cast<float>((col >> 8) & 0xffu);
              src[2] += weights[k] *
                        static_cast<float>((col >> 16) & 0xffu);
              src[3] += weights[k] *
                        static_cast<float>((col >> 24) & 0xffu);
            }
            const float alpha =
                (src[3] / 255.0f) *
                (static_cast<float>(atlas_rgba[texel + 3]) /
                 255.0f);
            if (alpha <= 0.0f) continue;
            const std::size_t pixel =
                (static_cast<std::size_t>(y) *
                     static_cast<std::size_t>(width) +
                 static_cast<std::size_t>(x)) *
                4;
            for (int ch = 0; ch < 3; ++ch) {
              const float tex = static_cast<float>(
                  atlas_rgba[texel + static_cast<std::size_t>(ch)]);
              const float shaded = src[ch] * tex / 255.0f;
              const float dst =
                  static_cast<float>(image[pixel + ch]);
              image[pixel + ch] = static_cast<std::uint8_t>(
                  std::clamp(shaded * alpha + dst * (1.0f - alpha),
                             0.0f, 255.0f));
            }
            image[pixel + 3] = 255;
          }
        }
      }
    }
  }
  return image;
}

std::size_t count_non_clear(const std::vector<std::uint8_t>& img,
                            const th::Color& bg) {
  std::size_t count = 0;
  for (std::size_t i = 0; i + 3 < img.size(); i += 4)
    if (img[i] != bg.r || img[i + 1] != bg.g ||
        img[i + 2] != bg.b)
      ++count;
  return count;
}

bool png_sig_ok(const std::vector<std::uint8_t>& png) {
  const std::uint8_t sig[8] = {137, 80, 78, 71,
                               13,  10, 26, 10};
  if (png.size() < 24) return false;
  for (int i = 0; i < 8; ++i)
    if (png[static_cast<std::size_t>(i)] != sig[i])
      return false;
  return true;
}
std::uint32_t png_be32(const std::vector<std::uint8_t>& png,
                       std::size_t at) {
  return (static_cast<std::uint32_t>(png[at]) << 24) |
         (static_cast<std::uint32_t>(png[at + 1]) << 16) |
         (static_cast<std::uint32_t>(png[at + 2]) << 8) |
         png[at + 3];
}

void write_evidence_png(const std::string& dir,
                        const char* name,
                        const std::vector<std::uint8_t>& image,
                        int width, int height) {
  std::filesystem::create_directories(dir);
  const std::string path = dir + "/" + name;
  const int written = stbi_write_png(
      path.c_str(), width, height, 4, image.data(), width * 4);
  check(written != 0, "evidence png written");
  std::ifstream in(path, std::ios::binary);
  std::vector<std::uint8_t> png(
      (std::istreambuf_iterator<char>(in)),
      std::istreambuf_iterator<char>());
  check(png_sig_ok(png), "evidence png signature");
  check(png_be32(png, 16) == static_cast<std::uint32_t>(width) &&
            png_be32(png, 20) ==
                static_cast<std::uint32_t>(height),
        "evidence png IHDR dimensions");
  check(png.size() > 5000, "evidence png size sane");
  std::printf("EVIDENCE png=%s bytes=%zu canvas=%dx%d\n",
              path.c_str(), png.size(), width, height);
}

struct Frame140 {
  p77::ParticleState state;
  par::ParticlePanel panel;
  p77::ParticleResult result;
};

void render_frame140(Frame140& frame, UiContext& ui, int width,
                     int height) {
  ui.begin_frame({}, width, height, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  frame.result = p77::draw_particle_panel(
      "Niagara System###particle", &frame.state, &frame.panel);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "particle panel submits geometry");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 780;
  UiContext ui;
  check(ui.init().ok(), "frame ui init");
  const auto capture = [&](const char* name) {
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font = ui.font_pixels(font_w, font_h);
    check(font != nullptr && font_w > 0,
          "frame font pixels");
    const th::Color bg = th::gray(18);
    const std::vector<std::uint8_t> image = rasterize(
        font, static_cast<int>(font_w),
        static_cast<int>(font_h), bg, width, height);
    check(count_non_clear(image, bg) > 30000, "frame ink");
    write_evidence_png(dir, name, image, width, height);
    return image;
  };

  Frame140 frame;
  frame.panel = make_panel(190.0, 1.2);
  {
    par::EmitterParams params = frame.panel.params();
    params.speed = 6.0;
    params.gravity = -1.0;
    params.spread_degrees = 30.0;
    params.size_start = 0.35;
    params.size_end = 0.08;
    params.color_curve.clear();
    par::ColorKey hot;
    hot.t = 0.0; hot.r = 1.0; hot.g = 0.62; hot.b = 0.18;
    hot.a = 1.0;
    params.color_curve.push_back(hot);
    par::ColorKey cool;
    cool.t = 1.0; cool.r = 0.35; cool.g = 0.75; cool.b = 1.0;
    cool.a = 0.0;
    params.color_curve.push_back(cool);
    check(frame.panel.set_params(params).empty(),
          "frame plume params");
  }
  // Legacy mirrors written externally are
  // adopted through the timeline path.
  frame.state.seed = 7;
  frame.state.preview_time_s = 2.5;
  check(p140::set_loop_mode140(
            &frame.state.timeline140,
            p140::LoopMode140::PingPong)
            .empty(),
        "frame pingpong");
  render_frame140(frame, ui, width, height);
  check(frame.result.draw.visible &&
            frame.result.timeline140.sample_valid &&
            frame.result.timeline140_probe.drawn &&
            frame.result.timeline140_probe.loop_mode ==
                "pingpong" &&
            frame.result.timeline140_probe.seed == 7 &&
            near(frame.result.timeline140_probe.effective_s,
                 2.5) &&
            frame.result.timeline140_probe.tick_marks > 4,
        "section inside particle panel, mirrors adopted");
  check(frame.state.timeline140.seed == 7 &&
            near(frame.state.preview_time_s, 2.5) &&
            frame.state.seed == 7,
        "mirrors rewritten from timeline");
  // Probe/sample hash equals a direct sample140
  // of the same timeline state.
  const p140::Sample140 direct = sample_of(
      frame.panel, frame.state.timeline140, "direct sample");
  check(direct.state_hash ==
                frame.result.timeline140.sample.state_hash &&
            direct.hash_hex ==
                frame.result.timeline140_probe.hash_hex &&
            contains(frame.result.timeline140_probe.footer,
                     "registry=68"),
        "panel sample hash matches direct sample");
  check(frame.result.particle_count == 228 &&
            frame.result.draw.rows_shown == 228,
        "canvas draws sampled particles");
  const std::vector<std::uint8_t> en_image =
      capture("particle140_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en particle panel rasterized");
  std::printf("EVIDENCE en footer=%s\n",
              frame.result.timeline140_probe.footer.c_str());

  // Playing advances the raw playhead by the
  // frame delta through tick140.
  frame.state.playing = true;
  const double raw_before = frame.state.timeline140.raw_time_s;
  render_frame140(frame, ui, width, height);
  check(frame.state.timeline140.raw_time_s > raw_before &&
            frame.state.preview_time_s ==
                frame.state.timeline140.raw_time_s,
        "playing advances playhead and mirror");
  frame.state.playing = false;
  render_frame140(frame, ui, width, height);
  check(!frame.state.timeline140.playing,
        "pause adopted from mirror");

  // Named seed-text refusal stands in the
  // section; the seed is unchanged.
  const std::string refusal = p140::set_seed_text140(
      &frame.state.timeline140, "not-a-seed");
  check(contains(refusal, "SeedTextInvalid") &&
            frame.state.timeline140.seed == 7,
        "frame seed refusal named, seed unchanged");
  frame.state.timeline140.last_error = refusal;
  std::snprintf(frame.state.timeline140.seed_buffer,
                sizeof(frame.state.timeline140.seed_buffer),
                "%s", "not-a-seed");
  render_frame140(frame, ui, width, height);
  check(frame.state.timeline140.seed == 7 &&
            frame.result.timeline140.sample_valid,
        "refused seed left timeline unchanged in frame");
  (void)capture("particle140_en_refused.png");

  // Null state refused by name (legacy path).
  p77::ParticleResult null_result = p77::draw_particle_panel(
      "Niagara System###particle", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "particle null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance140-20261227";
  test_verdict_and_mapping();
  test_transactional_edits();
  test_deterministic_resim();
  test_playback_tick();
  test_frames(dir);
  std::printf("editor140 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
