// One-hundred-forty-ninth cut B group: audio mixer
// console upgrade data layer (editor_mixer149.h),
// mounted as a section of the existing Audio panel
// (panels78 draw_audio over audio60) below the
// audio60 editor. Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - bus hierarchy (master / music / sfx / voice /
//     ambience / ui kinds, parent tree, depth), gain
//     dB / mute / solo audibility, authored preview
//     levels, ducking rules (trigger bus pushes
//     target bus down: threshold / reduction /
//     attack / hold / release, instant evaluation
//     sidechain max per node inherited by
//     descendants, envelope simulation ramps),
//     named diagnostics (gain out of range, muted+
//     solo, self-ducking, ducking cycle, orphan
//     rule withheld), meter maths pure functions
//     (peak / RMS / crest / DC / clipped, silence
//     floor, bar fraction, peak decay, sine synth);
//   - transactional edits (add / remove / rename
//     bus with orphaning and orphan-adoption
//     refusal, set parent / kind / gain / muted /
//     solo / preview, add / remove rule, set rule
//     trigger / target / threshold / reduction /
//     envelope / enabled, demo, clear) with named
//     refusals byte-identical, including edits that
//     would create a diagnostic;
//   - strict serialization round-trip (orphan rule
//     and illegal gain round-trip as diagnostics)
//     and named malformed-text refusals;
//   - headless Audio panel frames (the real
//     draw_audio with the mixer section inside)
//     CPU-rasterized to PNG evidence: authored demo
//     diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: real audio output / listening
// NOT_DONE (owner's call, not self-judged),
// persistence NOT_DONE; real window / real click /
// GPU NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only). A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor149.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance149-20261227).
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

#include "weftforge/editor/editor_audio60.h"
#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_mixer149.h"
#include "weftforge/editor/editor_panels78.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_theme108.h"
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

namespace mix = wf::editor::mixer149;
namespace aud60 = wf::editor::audio60;
namespace p78 = wf::editor::panels78;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const mix::BusRow149* bus_row_of(
    const std::vector<mix::BusRow149>& rows,
    const char* id) {
  for (const mix::BusRow149& row : rows)
    if (row.id == id) return &row;
  return nullptr;
}
const mix::RuleRow149* rule_row_of(
    const std::vector<mix::RuleRow149>& rows,
    const char* id) {
  for (const mix::RuleRow149& row : rows)
    if (row.id == id) return &row;
  return nullptr;
}
const mix::Diagnostic149* diagnostic_of(
    const std::vector<mix::Diagnostic149>& diagnostics,
    mix::DiagnosticKind149 kind) {
  for (const mix::Diagnostic149& diagnostic : diagnostics)
    if (diagnostic.kind == kind) return &diagnostic;
  return nullptr;
}
mix::Bus149 make_bus(const char* id, mix::BusKind149 kind,
                     const char* parent, double gain) {
  mix::Bus149 bus;
  bus.id = id;
  bus.kind = kind;
  bus.parent_id = parent;
  bus.gain_db = gain;
  bus.preview_level_db = -18.0;
  return bus;
}
mix::Rule149 make_rule(const char* id, const char* trigger,
                       const char* target) {
  mix::Rule149 rule;
  rule.id = id;
  rule.trigger_bus = trigger;
  rule.target_bus = target;
  return rule;
}
void refused_edit(mix::State149& state,
                  const std::string& error,
                  const char* needle, const char* what) {
  check(contains(error, needle), what);
  check(mix::serialize149(state) ==
            mix::serialize149(mix::make_demo_state149()),
        "refused edit leaves state byte-identical");
}

void test_verdict_and_demo() {
  check(!mix::kRealWindowVerified &&
            !mix::kRealClickVerified &&
            !mix::kGpuVerified &&
            !mix::kRegisteredAsPanel &&
            mix::kEmbeddedInAudioPanel &&
            mix::kEditorAppMounted &&
            !mix::kRealAudioOutputDone &&
            !mix::kListeningJudged &&
            !mix::kPersistenceDone &&
            mix::kAuthoredMixerOnly &&
            mix::kAppPanelCount149 == 68 &&
            !mix::kA3Authorized &&
            !mix::kBeyondUeClaimed,
        "verdict flags: section, not done, not verified");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
  const auto codepoints =
      c112::app_codepoints112(rc::app_i18n_table118());
  check(codepoints.ok() && codepoints.entries == 114 &&
            codepoints.merge_codepoints.size() == 359,
        "CJK atlas merge 359 ripple zero");
  check(contains(mix::claim_real_audio_output149(),
                 "RealAudioOutputNotDone") &&
            contains(mix::claim_listening149(),
                     "ListeningNotDone") &&
            contains(mix::claim_persistence149(),
                     "PersistenceNotDone") &&
            contains(mix::claim_real_gpu149(),
                     "RealGpuNotVerified"),
        "honest-gap claims refused by name");

  const mix::State149 fallback =
      mix::make_default_state149();
  check(fallback.buses.size() == 1 &&
            fallback.buses[0].id == "master" &&
            fallback.buses[0].kind ==
                mix::BusKind149::Master &&
            fallback.rules.empty() &&
            mix::validate_state149(fallback).empty() &&
            mix::diagnostics149(fallback).empty() &&
            mix::summary149(fallback).status == "ok",
        "default state is the master bus only");

  const mix::State149 demo = mix::make_demo_state149();
  check(mix::validate_state149(demo).empty(),
        "demo validates structurally with diagnostics");
  const mix::Summary149 summary = mix::summary149(demo);
  check(summary.bus_count == 7 && summary.rule_count == 7 &&
            summary.audible_count == 6 &&
            summary.muted_count == 1 &&
            summary.solo_count == 0 &&
            summary.active_rule_count == 2 &&
            summary.excluded_rule_count == 4 &&
            summary.inactive_rule_count == 1 &&
            summary.diagnostic_count == 4 &&
            summary.status == "4 diagnostics",
        "demo summary counts exact");
  const std::vector<mix::Diagnostic149> diagnostics =
      mix::diagnostics149(demo);
  const mix::Diagnostic149* gain = diagnostic_of(
      diagnostics, mix::DiagnosticKind149::GainOutOfRange);
  const mix::Diagnostic149* cycle = diagnostic_of(
      diagnostics, mix::DiagnosticKind149::DuckingCycle);
  const mix::Diagnostic149* self = diagnostic_of(
      diagnostics, mix::DiagnosticKind149::SelfDucking);
  const mix::Diagnostic149* orphan = diagnostic_of(
      diagnostics, mix::DiagnosticKind149::OrphanRule);
  check(gain != nullptr && gain->bus_id == "ui" &&
            contains(gain->detail, "gain_db=18") &&
            cycle != nullptr &&
            cycle->rule_id == "duck_ambience_sfx" &&
            cycle->other_rule_id == "duck_sfx_ambience" &&
            self != nullptr &&
            self->rule_id == "duck_self_ambience" &&
            orphan != nullptr &&
            orphan->rule_id == "duck_orphan_legacy" &&
            orphan->trigger_bus == "legacy_bus" &&
            contains(orphan->detail, "missing=trigger"),
        "demo carries exactly the 4 named diagnostics");

  const std::vector<mix::BusRow149> buses =
      mix::bus_rows149(demo);
  const mix::BusRow149* music = bus_row_of(buses, "music");
  const mix::BusRow149* combat =
      bus_row_of(buses, "music_combat");
  const mix::BusRow149* voice = bus_row_of(buses, "voice");
  const mix::BusRow149* ambience =
      bus_row_of(buses, "ambience");
  const mix::BusRow149* ui = bus_row_of(buses, "ui");
  check(music != nullptr && music->kind == "music" &&
            music->depth == 1 &&
            near(music->effective_gain_db, -6.0) &&
            near(music->ducking_db, 12.0) &&
            near(music->net_db, -18.0) && music->audible &&
            music->status == "ok",
        "music row ducked 12 dB by voice at preview");
  check(combat != nullptr && combat->depth == 2 &&
            combat->parent_id == "music" &&
            near(combat->effective_gain_db, -10.0) &&
            near(combat->ducking_db, 12.0) &&
            near(combat->net_db, -22.0),
        "combat child inherits ancestor ducking");
  check(voice != nullptr && near(voice->net_db, 0.0) &&
            voice->audible,
        "voice row unducked at preview");
  check(ambience != nullptr &&
            near(ambience->effective_gain_db, -12.0) &&
            near(ambience->ducking_db, 8.0) &&
            near(ambience->net_db, -20.0),
        "ambience ducked 8 dB, cycle/self excluded");
  check(ui != nullptr && ui->muted && !ui->audible &&
            near(ui->gain_db, 18.0) &&
            ui->status == "GainOutOfRange",
        "ui row muted with illegal gain named");
  const std::vector<mix::RuleRow149> rules =
      mix::rule_rows149(demo);
  const mix::RuleRow149* voice_music =
      rule_row_of(rules, "duck_voice_music");
  const mix::RuleRow149* sfx_music =
      rule_row_of(rules, "duck_sfx_music");
  const mix::RuleRow149* orphan_row =
      rule_row_of(rules, "duck_orphan_legacy");
  check(voice_music != nullptr &&
            voice_music->active_at_preview &&
            voice_music->status == "ok" &&
            sfx_music != nullptr &&
            !sfx_music->active_at_preview &&
            sfx_music->status == "ok" &&
            orphan_row != nullptr && orphan_row->orphan &&
            orphan_row->status == "OrphanRule",
        "rule rows active/inactive/orphan exact");

  const std::string footer = mix::describe149(demo);
  check(contains(footer, "registry=68") &&
            contains(footer, "i18n=114") &&
            contains(footer, "cjk_merge=359") &&
            contains(footer, "real_audio_output=NOT_DONE") &&
            contains(footer, "listening=NOT_DONE") &&
            contains(footer, "persistence=NOT_DONE") &&
            contains(footer, "real_window=NOT_VERIFIED"),
        "footer caliber");
}

void test_ducking_and_meter() {
  const mix::State149 demo = mix::make_demo_state149();
  const mix::LevelMap149 preview =
      mix::preview_levels149(demo);
  const mix::DuckingQuery149 music_duck =
      mix::ducking_for_bus149(demo, "music", preview);
  check(music_duck.known &&
            near(music_duck.reduction_db, 12.0) &&
            music_duck.active_rule_ids.size() == 1 &&
            music_duck.active_rule_ids[0] ==
                "duck_voice_music" &&
            music_duck.excluded_rule_ids.size() == 1 &&
            music_duck.excluded_rule_ids[0] ==
                "duck_orphan_legacy",
        "preview ducking: voice active, orphan excluded");

  mix::LevelMap149 loud;
  loud.push_back(std::make_pair(std::string("voice"), -30.0));
  loud.push_back(std::make_pair(std::string("sfx"), -5.0));
  const mix::DuckingQuery149 sfx_duck =
      mix::ducking_for_bus149(demo, "music", loud);
  check(sfx_duck.known && near(sfx_duck.reduction_db, 6.0),
        "sfx alone above threshold ducks music 6 dB");
  loud[0].second = -5.0;
  const mix::DuckingQuery149 both_duck =
      mix::ducking_for_bus149(demo, "music", loud);
  check(both_duck.known &&
            near(both_duck.reduction_db, 12.0) &&
            both_duck.active_rule_ids.size() == 2,
        "two active rules take sidechain max, not sum");
  const mix::LevelMap149 none;
  const mix::DuckingQuery149 no_levels =
      mix::ducking_for_bus149(demo, "music", none);
  check(no_levels.known &&
            near(no_levels.reduction_db, 0.0),
        "no supplied trigger level fires nothing");
  check(!mix::ducking_for_bus149(demo, "nope", preview)
             .known &&
            contains(mix::ducking_for_bus149(demo, "nope",
                                             preview)
                         .status,
                     "BusUnknown"),
        "ducking unknown target withheld");
  mix::LevelMap149 bad;
  bad.push_back(std::make_pair(std::string("ghost"), -5.0));
  check(contains(
            mix::ducking_for_bus149(demo, "music", bad).status,
            "LevelBusUnknown"),
        "ducking unknown level bus withheld");
  bad[0].first = "voice";
  bad.push_back(std::make_pair(std::string("voice"), -6.0));
  check(contains(
            mix::ducking_for_bus149(demo, "music", bad).status,
            "LevelDuplicate"),
        "ducking duplicate level withheld");
  bad.pop_back();
  bad[0].second =
      std::numeric_limits<double>::quiet_NaN();
  check(contains(
            mix::ducking_for_bus149(demo, "music", bad).status,
            "LevelNotFinite"),
        "ducking non-finite level withheld");

  const mix::EffectiveGain149 combat_gain =
      mix::effective_gain149(demo, "music_combat", preview);
  check(combat_gain.known && combat_gain.audible &&
            near(combat_gain.gain_db, -10.0) &&
            near(combat_gain.ducking_db, 12.0) &&
            near(combat_gain.net_db, -22.0),
        "effective gain sums chain minus ducking");
  check(!mix::effective_gain149(demo, "nope", preview)
             .known,
        "effective gain unknown bus withheld");

  // Mute/solo audibility.
  mix::State149 soloed = demo;
  check(mix::set_bus_solo149(&soloed, "voice", true).empty() &&
            mix::bus_audible149(soloed, "voice") &&
            mix::bus_audible149(soloed, "master") &&
            !mix::bus_audible149(soloed, "music") &&
            !mix::bus_audible149(soloed, "music_combat"),
        "solo voice keeps voice+master, silences rest");
  mix::State149 muted = demo;
  check(mix::set_bus_muted149(&muted, "music", true)
                .empty() &&
            !mix::bus_audible149(muted, "music_combat") &&
            mix::bus_audible149(muted, "sfx"),
        "muted music silences its subtree only");

  // Envelope simulation: attack 50ms, hold 100ms,
  // release 400ms, reduction 12 dB, dt 25ms.
  std::vector<double> levels;
  levels.push_back(-30.0);
  levels.push_back(-12.0);
  levels.push_back(-12.0);
  for (int i = 0; i < 6; ++i) levels.push_back(-30.0);
  const mix::DuckingSim149 sim = mix::simulate_ducking149(
      demo, "duck_voice_music", levels, 25.0);
  check(sim.known && sim.reductions_db.size() == 9 &&
            near(sim.reductions_db[0], 0.0) &&
            near(sim.reductions_db[1], 6.0) &&
            near(sim.reductions_db[2], 12.0) &&
            near(sim.reductions_db[3], 12.0) &&
            near(sim.reductions_db[6], 12.0) &&
            near(sim.reductions_db[7], 11.25) &&
            near(sim.reductions_db[8], 10.5) &&
            near(sim.peak_reduction_db, 12.0),
        "ducking envelope attack/hold/release exact");
  check(contains(mix::simulate_ducking149(
                     demo, "nope", levels, 25.0)
                     .status,
                 "RuleUnknown") &&
            contains(mix::simulate_ducking149(
                         demo, "duck_orphan_legacy", levels,
                         25.0)
                         .status,
                     "OrphanRule") &&
            contains(mix::simulate_ducking149(
                         demo, "duck_self_ambience", levels,
                         25.0)
                         .status,
                     "SelfDucking") &&
            contains(mix::simulate_ducking149(
                         demo, "duck_ambience_sfx", levels,
                         25.0)
                         .status,
                     "DuckingCycle"),
        "simulation excluded rules withheld by name");
  const std::vector<double> empty_levels;
  check(contains(mix::simulate_ducking149(
                     demo, "duck_voice_music", empty_levels,
                     25.0)
                     .status,
                 "SimLevelsEmpty") &&
            contains(mix::simulate_ducking149(
                         demo, "duck_voice_music", levels,
                         0.0)
                         .status,
                     "SimDtInvalid"),
        "simulation empty/dt withheld");
  std::vector<double> nan_levels;
  nan_levels.push_back(
      std::numeric_limits<double>::quiet_NaN());
  check(contains(mix::simulate_ducking149(
                     demo, "duck_voice_music", nan_levels,
                     25.0)
                     .status,
                 "LevelNotFinite"),
        "simulation non-finite level withheld");
  mix::State149 disabled = demo;
  check(mix::set_rule_enabled149(&disabled,
                                 "duck_voice_music", false)
                .empty() &&
            contains(mix::simulate_ducking149(
                         disabled, "duck_voice_music", levels,
                         25.0)
                         .status,
                     "RuleDisabled"),
        "simulation disabled rule withheld");

  // Meter maths.
  const mix::Samples149 sine =
      mix::synth_sine149(0.0, 440.0, 48000.0, 4800);
  check(sine.known && sine.samples.size() == 4800,
        "sine synth deterministic block");
  const mix::Meter149 sine_meter = mix::meter149(sine.samples);
  check(sine_meter.known && sine_meter.peak_db <= 0.0 &&
            sine_meter.peak_db > -0.01 &&
            near(sine_meter.rms_db, -3.0103, 0.01) &&
            near(sine_meter.crest_db, 3.0103, 0.01) &&
            sine_meter.clipped_count == 8 &&
            !sine_meter.silent,
        "sine meter peak/RMS/crest, peak touches "
            "full scale at 8 samples");
  std::vector<double> dc;
  dc.push_back(0.5);
  dc.push_back(0.5);
  const mix::Meter149 dc_meter = mix::meter149(dc);
  check(dc_meter.known &&
            near(dc_meter.peak_db, -6.0206, 0.001) &&
            near(dc_meter.rms_db, -6.0206, 0.001) &&
            near(dc_meter.crest_db, 0.0, 0.001) &&
            near(dc_meter.dc_offset, 0.5),
        "DC meter peak=RMS, crest zero");
  std::vector<double> clipped;
  clipped.push_back(1.0);
  clipped.push_back(-1.0);
  clipped.push_back(0.5);
  check(mix::meter149(clipped).clipped_count == 2,
        "clipped samples counted at |x|>=1");
  std::vector<double> silence;
  silence.push_back(0.0);
  silence.push_back(0.0);
  const mix::Meter149 silent_meter = mix::meter149(silence);
  check(silent_meter.known && silent_meter.silent &&
            near(silent_meter.peak_db, -120.0) &&
            near(silent_meter.rms_db, -120.0) &&
            silent_meter.status == "silence_floor",
        "silence floored at -120 dB disclosed");
  const std::vector<double> no_samples;
  check(contains(mix::meter149(no_samples).status,
                 "MeterEmpty"),
        "empty meter withheld");
  std::vector<double> nan_sample;
  nan_sample.push_back(
      std::numeric_limits<double>::quiet_NaN());
  check(contains(mix::meter149(nan_sample).status,
                 "MeterSampleNotFinite"),
        "non-finite sample withheld");
  check(near(mix::linear_to_db149(1.0).value_db, 0.0) &&
            near(mix::linear_to_db149(0.0).value_db, -120.0) &&
            !mix::linear_to_db149(-1.0).known &&
            !mix::linear_to_db149(
                 std::numeric_limits<double>::quiet_NaN())
                 .known &&
            near(mix::db_to_linear149(-6.0206).value_db, 0.5,
                 0.001) &&
            !mix::db_to_linear149(
                 std::numeric_limits<double>::infinity())
                 .known,
        "dB/linear conversions and refusals");
  check(near(mix::meter_fraction149(-30.0, -60.0, 0.0).value,
             0.5) &&
            mix::meter_fraction149(-90.0, -60.0, 0.0).status ==
                "clamped_floor" &&
            mix::meter_fraction149(3.0, -60.0, 0.0).status ==
                "clamped_ceil" &&
            !mix::meter_fraction149(-30.0, 0.0, -60.0).known,
        "meter bar fraction clamp disclosed");
  check(near(mix::peak_decay149(-3.0, -20.0, 1000.0, 12.0)
                 .value_db,
             -15.0) &&
            near(mix::peak_decay149(-3.0, -10.0, 1000.0, 12.0)
                     .value_db,
                 -10.0) &&
            !mix::peak_decay149(-3.0, -20.0, -1.0, 12.0)
                 .known,
        "peak decay ballistics");
  check(!mix::synth_sine149(20.0, 440.0, 48000.0, 100)
             .known &&
            !mix::synth_sine149(0.0, 24000.0, 48000.0, 100)
                 .known &&
            !mix::synth_sine149(0.0, 440.0, 48000.0, 0)
                 .known,
        "synth invalid parameters withheld");
}

void test_edits_and_refusals() {
  mix::State149 state = mix::make_demo_state149();
  // Bus edits refused by name, byte-identical.
  refused_edit(state,
               mix::add_bus149(&state, make_bus(
                   "music", mix::BusKind149::Music,
                   "master", -6.0)),
               "DuplicateBus", "add duplicate bus refused");
  refused_edit(state,
               mix::add_bus149(&state, make_bus(
                   "extra", mix::BusKind149::Custom,
                   "master", 18.0)),
               "GainOutOfRange",
               "add bus illegal gain refused");
  mix::Bus149 muted_solo = make_bus(
      "extra", mix::BusKind149::Custom, "master", -6.0);
  muted_solo.muted = true;
  muted_solo.solo = true;
  refused_edit(state, mix::add_bus149(&state, muted_solo),
               "MutedSolo", "add muted+solo bus refused");
  refused_edit(state,
               mix::add_bus149(&state, make_bus(
                   "extra", mix::BusKind149::Master,
                   "master", 0.0)),
               "MasterKindNotRoot",
               "master kind below root refused");
  refused_edit(state,
               mix::add_bus149(&state, make_bus(
                   "extra", mix::BusKind149::Custom, "",
                   0.0)),
               "RootKindNotMaster",
               "non-master second root refused");
  refused_edit(state,
               mix::add_bus149(&state, make_bus(
                   "extra", mix::BusKind149::Master, "",
                   0.0)),
               "RootCountInvalid",
               "second master root refused");
  refused_edit(state,
               mix::add_bus149(&state, make_bus(
                   "extra", mix::BusKind149::Custom,
                   "ghost", 0.0)),
               "BusParentDangling",
               "add bus dangling parent refused");
  refused_edit(state, mix::remove_bus149(&state, "master"),
               "MasterRemovalRefused",
               "master removal refused");
  refused_edit(state, mix::remove_bus149(&state, "music"),
               "BusInUse", "bus with child removal refused");
  refused_edit(state, mix::remove_bus149(&state, "nope"),
               "BusUnknown", "remove unknown bus refused");
  refused_edit(state,
               mix::rename_bus149(&state, "master", "main"),
               "MasterRenameRefused", "master rename refused");
  refused_edit(state,
               mix::rename_bus149(&state, "ui", "music"),
               "DuplicateBus", "rename onto existing refused");
  refused_edit(state,
               mix::rename_bus149(&state, "ui", "legacy_bus"),
               "OrphanAdoptionRefused",
               "rename adopting orphan rule refused");
  refused_edit(state,
               mix::set_bus_parent149(&state, "master",
                                      "music"),
               "MasterReparentRefused",
               "master reparent refused");
  refused_edit(state,
               mix::set_bus_parent149(&state, "music",
                                      "music_combat"),
               "BusParentCycle", "parent cycle refused");
  refused_edit(state,
               mix::set_bus_parent149(&state, "music", ""),
               "RootCountInvalid",
               "reparent to root refused");
  refused_edit(state,
               mix::set_bus_kind149(&state, "music",
                                    mix::BusKind149::Master),
               "MasterKindNotRoot",
               "kind master below root refused");
  refused_edit(state,
               mix::set_bus_kind149(&state, "master",
                                    mix::BusKind149::Music),
               "RootKindNotMaster",
               "root kind change refused");
  refused_edit(state,
               mix::set_bus_gain149(&state, "music", 18.0),
               "GainOutOfRange", "illegal gain edit refused");
  refused_edit(state,
               mix::set_bus_gain149(
                   &state, "music",
                   std::numeric_limits<double>::quiet_NaN()),
               "GainOutOfRange", "NaN gain edit refused");
  refused_edit(state,
               mix::set_bus_solo149(&state, "ui", true),
               "MutedSolo",
               "solo on muted bus refused");
  refused_edit(state,
               mix::set_bus_preview149(&state, "music", 30.0),
               "PreviewLevelOutOfRange",
               "preview level out of range refused");

  // Rule edits refused by name, byte-identical.
  refused_edit(state,
               mix::add_rule149(&state, make_rule(
                   "duck_new", "voice", "voice")),
               "SelfDucking", "add self rule refused");
  refused_edit(state,
               mix::add_rule149(&state, make_rule(
                   "duck_new", "music", "voice")),
               "DuckingCycle",
               "add cycle-closing rule refused");
  refused_edit(state,
               mix::add_rule149(&state, make_rule(
                   "duck_new", "ghost", "music")),
               "OrphanRule", "add orphan rule refused");
  refused_edit(state,
               mix::add_rule149(&state, make_rule(
                   "duck_new", "voice", "music")),
               "DuplicateDuckingPair",
               "add duplicate pair refused");
  refused_edit(state,
               mix::add_rule149(&state, make_rule(
                   "duck_voice_music", "sfx", "voice")),
               "DuplicateRule", "add duplicate rule refused");
  mix::Rule149 bad_threshold =
      make_rule("duck_new", "sfx", "voice");
  bad_threshold.threshold_db = 3.0;
  refused_edit(state, mix::add_rule149(&state, bad_threshold),
               "ThresholdOutOfRange",
               "threshold out of range refused");
  mix::Rule149 bad_reduction =
      make_rule("duck_new", "sfx", "voice");
  bad_reduction.reduction_db = 0.0;
  refused_edit(state, mix::add_rule149(&state, bad_reduction),
               "ReductionOutOfRange",
               "zero reduction refused");
  refused_edit(state,
               mix::set_rule_envelope149(
                   &state, "duck_voice_music", 6000.0, 0.0,
                   400.0),
               "AttackOutOfRange",
               "attack out of range refused");
  refused_edit(state,
               mix::set_rule_trigger149(
                   &state, "duck_voice_music", "music"),
               "SelfDucking",
               "retarget trigger to self refused");
  refused_edit(state,
               mix::set_rule_target149(
                   &state, "duck_voice_music", "ghost"),
               "OrphanRule",
               "retarget to missing bus refused");
  refused_edit(state, mix::remove_rule149(&state, "nope"),
               "RuleUnknown", "remove unknown rule refused");
  check(contains(mix::add_bus149(nullptr, muted_solo),
                 "NullTarget") &&
            contains(mix::load_demo149(nullptr),
                     "NullTarget") &&
            contains(mix::clear149(nullptr), "NullTarget"),
        "null targets refused by name");

  // Successful edits and healing, one at a time.
  check(mix::set_bus_gain149(&state, "ui", -6.0).empty() &&
            mix::diagnostic_count149(state) == 3,
        "heal illegal gain, other diagnostics stand");
  check(mix::set_rule_threshold149(&state,
                                   "duck_orphan_legacy",
                                   -15.0)
                .empty(),
        "parameter edit on orphan rule not blocked");
  check(mix::remove_rule149(&state, "duck_orphan_legacy")
                .empty() &&
            mix::diagnostic_count149(state) == 2,
        "heal orphan rule");
  check(mix::remove_rule149(&state, "duck_self_ambience")
                .empty() &&
            mix::diagnostic_count149(state) == 1,
        "heal self-ducking rule");
  check(mix::set_rule_enabled149(&state,
                                 "duck_ambience_sfx", false)
                .empty() &&
            mix::diagnostic_count149(state) == 0 &&
            mix::summary149(state).status == "ok",
        "disable one cycle member heals cycle");
  const std::string healed = mix::serialize149(state);
  check(contains(mix::set_rule_enabled149(
                     &state, "duck_ambience_sfx", true),
                 "DuckingCycle") &&
            mix::serialize149(state) == healed,
        "re-enabling cycle member refused byte-identical");
  check(mix::rename_bus149(&state, "music", "score")
                .empty() &&
            mix::find_bus149(state, "music_combat")
                    ->parent_id == "score" &&
            mix::find_rule149(state, "duck_voice_music")
                    ->target_bus == "score",
        "rename rewrites parent and rule references");
  check(mix::add_bus149(&state, make_bus(
                            "dialogue", mix::BusKind149::Voice,
                            "master", -3.0))
                .empty() &&
            mix::add_rule149(&state, make_rule(
                                 "duck_dialogue_score",
                                 "dialogue", "score"))
                .empty(),
        "add bus and legal ducking rule");
  // Removing sfx orphans its rules in one transaction.
  check(mix::remove_bus149(&state, "sfx").empty(),
        "remove leaf bus");
  const std::vector<mix::Diagnostic149> after =
      mix::diagnostics149(state);
  check(after.size() == 3 &&
            diagnostic_of(after,
                          mix::DiagnosticKind149::OrphanRule) !=
                nullptr,
        "removed bus rules kept as orphan rows");
  check(mix::clear149(&state).empty() &&
            state.buses.size() == 1 && state.rules.empty(),
        "clear to master only");
  check(mix::load_demo149(&state).empty() &&
            mix::diagnostic_count149(state) == 4,
        "load demo restores diagnostics");
}

std::string replaced(std::string text, const char* from,
                     const char* to) {
  const std::size_t at = text.find(from);
  check(at != std::string::npos, "malformed fixture anchor");
  if (at != std::string::npos)
    text.replace(at, std::strlen(from), to);
  return text;
}

void test_serialization() {
  const mix::State149 demo = mix::make_demo_state149();
  const std::string text = mix::serialize149(demo);
  mix::State149 restored;
  check(mix::deserialize149(text, &restored).empty() &&
            mix::serialize149(restored) == text &&
            mix::diagnostic_count149(restored) == 4,
        "demo round-trips with diagnostics intact");
  const auto malformed = [&text](const std::string& bad,
                                 const char* needle,
                                 const char* what) {
    mix::State149 target = mix::make_demo_state149();
    const std::string before = mix::serialize149(target);
    check(contains(mix::deserialize149(bad, &target), needle),
          what);
    check(mix::serialize149(target) == before,
          "malformed text leaves target byte-identical");
  };
  malformed(replaced(text, "weftforge-mixer149 1",
                     "weftforge-mixer149 2"),
            "MalformedText:header", "bad header");
  malformed(replaced(text, "master_bus=master",
                     "master_bus=main"),
            "MasterBusMismatch", "bad master bus");
  malformed(replaced(text, "authored_only=1",
                     "authored_only=0"),
            "AuthoredOnlyRequired", "authored flag required");
  malformed(replaced(text, "buses count=7", "buses count=8"),
            "MalformedText", "bus count mismatch");
  malformed(replaced(text, "rules count=7", "rules count=6"),
            "MalformedText", "rule count mismatch");
  malformed(replaced(text, "bus id=music ", "bus id=sfx "),
            "DuplicateBus", "serialized duplicate bus");
  malformed(replaced(text, "kind=music parent=master",
                     "kind=score parent=master"),
            "BusKindUnknown", "unknown bus kind");
  malformed(replaced(text, "parent=music gain=-4",
                     "parent=ghost gain=-4"),
            "BusParentDangling", "serialized dangling parent");
  malformed(replaced(text, "gain=-6 muted=0",
                     "gain=nan muted=0"),
            "MalformedText:bus_line",
            "non-finite gain refused");
  malformed(replaced(text, "muted=1 solo=0 preview=-20",
                     "muted=2 solo=0 preview=-20"),
            "MalformedText:bus_line", "bad muted flag");
  malformed(replaced(text, "preview=-18\nbus id=music_combat",
                     "preview=30\nbus id=music_combat"),
            "PreviewLevelOutOfRange",
            "serialized preview out of range");
  malformed(replaced(text, "rule id=duck_sfx_music",
                     "rule id=duck_voice_music"),
            "DuplicateRule", "serialized duplicate rule");
  malformed(replaced(text, "threshold=-20",
                     "threshold=3"),
            "ThresholdOutOfRange",
            "serialized threshold out of range");
  malformed(replaced(text, "reduction=12", "reduction=0"),
            "ReductionOutOfRange",
            "serialized zero reduction");
  malformed(replaced(text, "attack=50", "attack=x"),
            "MalformedText:rule_line", "bad attack number");
  malformed(replaced(text, "enabled=1\nend", "enabled=2\nend"),
            "MalformedText:rule_line", "bad enabled flag");
  malformed(text.substr(0, text.size() - 4),
            "MalformedText:end_line", "missing end");
  malformed(text + "extra\n", "MalformedText:trailing",
            "trailing lines refused");
  malformed("", "MalformedText:header", "empty text");
  check(contains(mix::deserialize149(text, nullptr),
                 "NullTarget"),
        "deserialize null refused");

  // A healed state round-trips diagnostic-free.
  mix::State149 healed;
  check(mix::load_demo149(&healed).empty() &&
            mix::set_bus_gain149(&healed, "ui", -6.0)
                .empty() &&
            mix::remove_rule149(&healed, "duck_orphan_legacy")
                .empty() &&
            mix::remove_rule149(&healed, "duck_self_ambience")
                .empty() &&
            mix::set_rule_enabled149(&healed,
                                     "duck_ambience_sfx",
                                     false)
                .empty(),
        "healed state for round-trip");
  const std::string healed_text = mix::serialize149(healed);
  mix::State149 healed_restored;
  check(mix::deserialize149(healed_text, &healed_restored)
                .empty() &&
            mix::serialize149(healed_restored) ==
                healed_text &&
            mix::diagnostics149(healed_restored).empty(),
        "healed round-trip diagnostic-free");
}
// ---- Headless frames -----------------------------
// The real Audio panel
// (draw_audio) with the mixer section
// inside, CPU-rasterized.
// EditorApp::frame needs an RHI device, so this is
// the real panel window, not a captured whole
// EditorApp frame.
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




aud60::AudioPanel sample_panel() {
  aud60::AudioPanel panel;
  aud60::MixerBus master;
  master.id = "master";
  panel.buses.push_back(master);
  aud60::MixerBus music;
  music.id = "music";
  music.parent_id = "master";
  music.volume_db = -6.0;
  panel.buses.push_back(music);
  aud60::SpatialSource source;
  source.id = "voice_src";
  source.bus_id = "music";
  panel.sources.push_back(source);
  check(aud60::validate_panel(panel).empty(),
        "frame audio60 panel validates");
  return panel;
}

struct Frame149 {
  p78::AudioState state;
  aud60::AudioPanel panel;
  p78::AudioResult result;
};

void render_frame149(Frame149& frame, UiContext& ui,
                     int width, int height) {
  ui.begin_frame({}, width, height, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  frame.result = p78::draw_audio("Audio###audio",
                                 &frame.state, &frame.panel);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "audio panel submits geometry");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 1280;
  UiContext ui;
  check(ui.init().ok(), "frame ui init");
  const auto capture = [&](const char* name) {
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font =
        ui.font_pixels(font_w, font_h);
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

  Frame149 frame;
  frame.panel = sample_panel();
  frame.state.selected_bus = "music";
  mix::State149& mixer = frame.state.mixer149;
  check(mix::load_demo149(&mixer).empty(),
        "frame load authored demo");
  mixer.last_status =
      "loaded authored demo (7 buses, 7 ducking "
      "rules, 4 named diagnostics, nothing played)";
  mixer.last_error =
      "Mixer149GainOutOfRange:bus=ui:gain_db=18:"
      "range=-80..12";
  render_frame149(frame, ui, width, height);
  const mix::Probe149& probe = frame.result.mixer149_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.buses_shown == 2 &&
            frame.result.sources_shown == 1 &&
            probe.bus_count == 7 && probe.rule_count == 7 &&
            probe.audible_count == 6 &&
            probe.active_rule_count == 2 &&
            probe.excluded_rule_count == 4 &&
            probe.diagnostic_count == 4 &&
            probe.bus_rows.size() == 7 &&
            probe.rule_rows.size() == 7 &&
            probe.diagnostics.size() == 4 &&
            probe.authored_only,
        "mixer section inside audio panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "real_audio_output=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer,
                     "real_window=NOT_VERIFIED"),
        "footer caliber");
  const std::vector<std::uint8_t> en_image =
      capture("mixer149_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en audio panel rasterized");
  std::printf("EVIDENCE en footer=%s\n",
              probe.footer.c_str());

  // Heal every demo diagnostic through the API: gain
  // fixed, orphan and self rules removed, cycle
  // broken by disabling one member. Summary goes ok,
  // sibling rows read.
  check(mix::set_bus_gain149(&mixer, "ui", -6.0).empty() &&
            mix::remove_rule149(&mixer, "duck_orphan_legacy")
                .empty() &&
            mix::remove_rule149(&mixer, "duck_self_ambience")
                .empty() &&
            mix::set_rule_enabled149(&mixer,
                                     "duck_ambience_sfx",
                                     false)
                .empty(),
        "frame heal every demo diagnostic");
  mixer.last_error.clear();
  mixer.last_status =
      "all diagnostics healed (ui gain -6 dB, orphan "
      "and self rules removed, cycle broken; real "
      "audio output NOT_DONE)";
  render_frame149(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.bus_count == 7 && probe.rule_count == 5 &&
            probe.summary.status == "ok" &&
            probe.bus_rows.size() == 7 &&
            probe.bus_rows[1].status == "ok" &&
            near(probe.bus_rows[1].net_db, -18.0) &&
            probe.rule_rows.size() == 5,
        "healed mixer stands in frame, rows read");
  (void)capture("mixer149_en_healed.png");

  // Null targets refused by name (legacy paths).
  p78::AudioResult null_result = p78::draw_audio(
      "Audio###audio", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "audio null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance149-20261227";
  test_verdict_and_demo();
  test_ducking_and_meter();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor149 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
