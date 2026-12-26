// 124th cut B group: autosave configuration into
// the unified settings model + ini persistence
// (editor_settings110.h AutosaveSettings110 +
// editor_autosave_settings124.h bridge), closing
// the 123rd cut's named session-only gap.
// Covers:
//   - model defaults + transactional setters
//     (enabled / interval 5..3600 whole seconds /
//     payload cap 1 KiB..64 MiB), boundary values,
//     named bound refusals with the live settings
//     and revision untouched, same-value no-ops;
//   - multi-field patch with autosave
//     all-or-nothing; whole-model validation;
//   - serialization fifth block (begin autosave)
//     round-trip, pre-124 legacy file without the
//     block loading defaults, malformed autosave
//     block battery refused by name with the
//     parse target untouched;
//   - ini persistence four states (Disabled /
//     SeedDefault / LoadExisting / RefusedNamed)
//     on shuttleforge_editor_settings.v1.ini,
//     shutdown save only for clean seed/load,
//     real temp file where a refused file stays
//     byte-identical, legacy load migrating to
//     the block form on the clean shutdown write;
//   - bridge transactions: settings -> live
//     scheduler apply, direct set committing to
//     model + live together or neither, fractional
//     live interval refused by name not rounded,
//     bounds lockstep with autosave123;
//   - registration verdict: behaviour, not a
//     panel -- registry stays 68, i18n table 114;
//   - bilingual Autosave section copy, authored
//     zh in the CJK atlas merge (i18n106
//     authored_autosave_settings list + cjk112),
//     every drawn zh codepoint covered, glyphs
//     resolve in the UiContext font;
//   - headless settings-window en + zh frames
//     CPU-rasterized to PNG evidence (Autosave
//     section visible with non-default values,
//     injected checkbox click toggles the model
//     and applies to the live scheduler).
// Fixture names are neutral placeholders; no
// owner physical location appears in evidence.
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only); EditorApp::frame needs an
// RHI device, so the evidence is the real
// settings window in a display-less context, not
// a captured EditorApp frame (editor_app.cpp is
// syntax-checked separately; its panel/startup/
// setter paths drive exactly the bridge
// transactions exercised here); the real
// crash-recovery flow stays NOT_VERIFIED in a
// real process. A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext and
// vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb -O0
//   -Wall -Wextra -Wshadow -Werror
//   tests/test_editor124.cpp
//   src/editor/ui_context.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance124-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_autosave_settings124.h"
#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_settings111.h"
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
std::string replaced(std::string text, const char* from,
                     const char* to) {
  const std::size_t at = text.find(from);
  if (at != std::string::npos)
    text.replace(at, std::string(from).size(), to);
  return text;
}

namespace as = wf::editor::autosave123;
namespace br = wf::editor::autosave_settings124;
namespace rc = wf::editor::recent118;
namespace s110 = wf::editor::settings110;
namespace s111 = wf::editor::settings111;
namespace i18n = wf::editor::i18n106;
namespace th = wf::editor::theme108;
namespace c112 = wf::editor::cjk112;
using wf::editor::UiContext;
using s110::EditorSettings110;

EditorSettings110 modified_settings() {
  EditorSettings110 settings =
      s111::default_app_settings111();
  s110::AutosaveSettings110 autosave;
  autosave.enabled = false;
  autosave.interval_seconds = 300;
  autosave.max_payload_bytes = 16ull * 1024 * 1024;
  (void)s110::set_autosave110(&settings, autosave,
                              rc::app_registry118());
  return settings;
}

void test_flags_registry() {
  check(br::kEditorAppMounted && !br::kRegisteredAsPanel &&
            br::kAppPanelCount124 == 68 &&
            !br::kRealWindowVerified &&
            !br::kRealClickVerified &&
            !br::kGpuUploadVerified && !br::kA3Authorized &&
            !br::kBeyondUeClaimed,
        "124 flags behaviour not panel not verified");
  check(rc::app_registry118().panels.size() == 68 &&
            rc::stub_remaining118(rc::app_registry118()) == 0,
        "registry stays 68 stubs 0");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
  const EditorSettings110 settings = modified_settings();
  as::State123 state;
  check(br::apply_settings_autosave124(settings, &state)
            .empty(),
        "apply for describe");
  const std::string described =
      br::describe124(settings, state);
  check(contains(described, "panels=68") &&
            contains(described, "registered=false") &&
            contains(described, "in_sync=true") &&
            contains(described,
                     "settings_interval_s=300") &&
            contains(described, "live_interval_s=300") &&
            contains(described,
                     "a3_online_authorized=false"),
        "describe124 panels 68 in sync");
  check(contains(s110::describe_settings110(settings),
                 "autosave_enabled=false") &&
            contains(s110::describe_settings110(settings),
                     "autosave_interval_s=300") &&
            contains(s110::describe_settings110(settings),
                     "autosave_payload_cap=16777216"),
        "describe_settings110 names autosave");
}

void test_model_setters() {
  EditorSettings110 settings =
      s111::default_app_settings111();
  check(settings.autosave.enabled &&
            settings.autosave.interval_seconds == 120 &&
            settings.autosave.max_payload_bytes ==
                8ull * 1024 * 1024,
        "autosave defaults enabled 120s 8MiB");
  check(s110::validate_autosave110(settings.autosave)
            .empty() &&
            s110::validate_settings110(
                settings, rc::app_registry118())
                .empty(),
        "defaults validate");
  const std::uint64_t revision = settings.revision;
  check(s110::set_autosave_interval110(
            &settings, 120, rc::app_registry118())
                .empty() &&
            settings.revision == revision,
        "same-value interval no-op");
  check(s110::set_autosave_interval110(
            &settings, 5, rc::app_registry118())
                .empty() &&
            settings.autosave.interval_seconds == 5 &&
            settings.revision == revision + 1,
        "interval min boundary commits");
  check(s110::set_autosave_interval110(
            &settings, 3600, rc::app_registry118())
                .empty(),
        "interval max boundary commits");
  check(s110::set_autosave_payload_cap110(
            &settings, 1024, rc::app_registry118())
                .empty() &&
            s110::set_autosave_payload_cap110(
                &settings, 64ull * 1024 * 1024,
                rc::app_registry118())
                .empty(),
        "payload boundaries commit");
  check(s110::set_autosave_enabled110(
            &settings, false, rc::app_registry118())
                .empty() &&
            !settings.autosave.enabled,
        "enabled switch commits");

  const EditorSettings110 before = settings;
  struct Refusal {
    std::string error;
    const char* needle;
    const char* what;
  };
  EditorSettings110 probe = settings;
  const Refusal refusals[] = {
      {s110::set_autosave_interval110(
           &probe, 4, rc::app_registry118()),
       "AutosaveIntervalBelowMinRefused", "interval 4"},
      {s110::set_autosave_interval110(
           &probe, 3601, rc::app_registry118()),
       "AutosaveIntervalAboveMaxRefused", "interval 3601"},
      {s110::set_autosave_interval110(
           &probe, -5, rc::app_registry118()),
       "AutosaveIntervalBelowMinRefused", "interval -5"},
      {s110::set_autosave_payload_cap110(
           &probe, 1023, rc::app_registry118()),
       "AutosavePayloadCapBelowMinRefused", "payload 1023"},
      {s110::set_autosave_payload_cap110(
           &probe, 64ull * 1024 * 1024 + 1,
           rc::app_registry118()),
       "AutosavePayloadCapAboveMaxRefused",
       "payload 64MiB+1"},
      {s110::set_autosave110(nullptr, before.autosave),
       "NullTarget", "null settings"},
  };
  for (const Refusal& refusal : refusals)
    check(contains(refusal.error, refusal.needle),
          refusal.what);
  check(probe == before,
        "refused setters leave settings untouched");

  // Whole-model validation catches a mutated field.
  EditorSettings110 mutated = settings;
  mutated.autosave.interval_seconds = 1;
  check(contains(s110::validate_settings110(
                     mutated, rc::app_registry118()),
                 "AutosaveIntervalBelowMinRefused"),
        "validate catches mutated interval");
  check(!s110::serialize_settings110(
             mutated, rc::app_registry118())
             .ok(),
        "serialize mutated refused");

  // Patch: autosave + theme all-or-nothing.
  EditorSettings110 patched =
      s111::default_app_settings111();
  const EditorSettings110 patched_before = patched;
  s110::SettingsPatch110 patch;
  patch.theme = th::ThemeId::Light;
  s110::AutosaveSettings110 bad;
  bad.interval_seconds = 9999;
  patch.autosave = bad;
  check(contains(s110::apply_patch110(
                     &patched, patch,
                     rc::app_registry118()),
                 "PatchRefused") &&
            patched == patched_before,
        "patch illegal autosave all-or-nothing");
  s110::AutosaveSettings110 good;
  good.enabled = false;
  good.interval_seconds = 60;
  good.max_payload_bytes = 2048;
  patch.autosave = good;
  check(s110::apply_patch110(&patched, patch,
                             rc::app_registry118())
                .empty() &&
            patched.theme.current == th::ThemeId::Light &&
            patched.autosave == good &&
            patched.revision == patched_before.revision + 1,
        "patch autosave commits once");
}

void test_serialization() {
  const EditorSettings110 settings = modified_settings();
  const s110::SerializeResult110 serialized =
      s110::serialize_settings110(settings,
                                  rc::app_registry118());
  check(serialized.ok(), "serialize ok");
  check(contains(serialized.text, "begin autosave\n") &&
            contains(serialized.text, "enabled=false\n") &&
            contains(serialized.text,
                     "interval_seconds=300\n") &&
            contains(serialized.text,
                     "max_payload_bytes=16777216\n") &&
            contains(serialized.text, "end autosave\n"),
        "serialize autosave block lines");
  check(serialized.text.find("end visibility\n") <
            serialized.text.find("begin autosave\n"),
        "autosave block after visibility");
  EditorSettings110 parsed;
  check(s110::parse_settings110(serialized.text, &parsed,
                                rc::app_registry118())
            .empty() &&
            parsed == settings,
        "parse round-trip equal");
  check(s110::serialize_settings110(parsed,
                                    rc::app_registry118())
                .text == serialized.text,
        "re-serialize identical");

  // Pre-124 legacy file: no autosave block.
  const std::size_t block_at =
      serialized.text.find("begin autosave\n");
  const std::string legacy =
      serialized.text.substr(0, block_at);
  EditorSettings110 legacy_parsed;
  check(s110::parse_settings110(legacy, &legacy_parsed,
                                rc::app_registry118())
            .empty(),
        "legacy file without block loads");
  check(legacy_parsed.autosave ==
                s110::AutosaveSettings110() &&
            legacy_parsed.revision == settings.revision,
        "legacy autosave defaults other fields kept");
  const std::string migrated =
      s110::serialize_settings110(legacy_parsed,
                                  rc::app_registry118())
          .text;
  check(contains(migrated, "begin autosave\n") &&
            contains(migrated, "interval_seconds=120\n"),
        "legacy re-serialize writes block defaults");

  // Malformed autosave block battery.
  struct Tamper {
    std::string text;
    const char* needle;
    const char* what;
  };
  const std::string& text = serialized.text;
  const Tamper tampers[] = {
      {replaced(text, "enabled=false", "enabled=yes"),
       "block_autosave", "enabled yes"},
      {replaced(text, "interval_seconds=300",
                "interval_seconds=4"),
       "AutosaveIntervalBelowMinRefused", "interval 4"},
      {replaced(text, "interval_seconds=300",
                "interval_seconds=3601"),
       "interval_seconds_range", "interval 3601"},
      {replaced(text, "interval_seconds=300",
                "interval_seconds=0300"),
       "block_autosave", "interval leading zero"},
      {replaced(text, "interval_seconds=300",
                "interval_seconds=-300"),
       "block_autosave", "interval negative"},
      {replaced(text, "max_payload_bytes=16777216",
                "max_payload_bytes=1023"),
       "AutosavePayloadCapBelowMinRefused", "payload 1023"},
      {replaced(text, "max_payload_bytes=16777216",
                "max_payload_bytes=67108865"),
       "AutosavePayloadCapAboveMaxRefused",
       "payload 64MiB+1"},
      {replaced(text, "enabled=false\ninterval_seconds=300",
                "interval_seconds=300\nenabled=false"),
       "block_autosave", "field order swapped"},
      {replaced(text, "max_payload_bytes=16777216\n", ""),
       "block_autosave", "payload line missing"},
      {replaced(text, "end autosave\n",
                "extra=1\nend autosave\n"),
       "block_autosave", "extra line in block"},
      {replaced(text, "end autosave\n", ""), "block_end",
       "block end missing"},
      {text + "extra=1\n", "trailing_lines",
       "trailing after block"},
      {replaced(text, "begin autosave", "begin autosave2"),
       "block_begin", "block name wrong"},
  };
  for (const Tamper& tamper : tampers) {
    EditorSettings110 target = settings;
    const std::string error = s110::parse_settings110(
        tamper.text, &target, rc::app_registry118());
    check(contains(error, tamper.needle), tamper.what);
    check(target == settings, "tamper target untouched");
  }
}

std::string read_file(const std::filesystem::path& path) {
  std::ifstream in(path, std::ios::binary);
  std::ostringstream buffer;
  buffer << in.rdbuf();
  return buffer.str();
}
bool write_file(const std::filesystem::path& path,
                const std::string& text) {
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  out << text;
  return out.good();
}

void test_persistence() {
  const EditorSettings110 settings = modified_settings();
  const std::string text =
      s110::serialize_settings110(settings,
                                  rc::app_registry118())
          .text;
  check(s110::settings_ini_filename110(1) ==
            "shuttleforge_editor_settings.v1.ini",
        "settings ini filename v1 sibling");

  // Disabled: no save even with a file present.
  s110::SettingsStartup110 startup =
      s110::decide_settings_startup110(
          false, "cfg", text, rc::app_registry118());
  check(startup.decision ==
                s110::SettingsStartupDecision110::Disabled &&
            !startup.persistence_active(),
        "startup disabled");
  check(contains(s110::prepare_settings_save110(
                     startup, settings,
                     rc::app_registry118())
                     .error,
                 "decision=disabled"),
        "disabled save refused");

  // Seed: shutdown writes the autosave block.
  startup = s110::decide_settings_startup110(
      true, "cfg", std::nullopt, rc::app_registry118());
  check(startup.decision ==
            s110::SettingsStartupDecision110::SeedDefault,
        "startup seed");
  s110::SettingsSave110 save =
      s110::prepare_settings_save110(
          startup, settings, rc::app_registry118());
  check(save.ok() && save.text == text &&
            contains(save.text, "interval_seconds=300"),
        "seed save writes autosave block");

  // Load: autosave values come back.
  startup = s110::decide_settings_startup110(
      true, "cfg", text, rc::app_registry118());
  check(startup.decision ==
                s110::SettingsStartupDecision110::
                    LoadExisting &&
            startup.settings == settings,
        "startup load autosave equal");

  // Legacy load: defaults, clean save migrates.
  const std::string legacy =
      text.substr(0, text.find("begin autosave\n"));
  startup = s110::decide_settings_startup110(
      true, "cfg", legacy, rc::app_registry118());
  check(startup.decision ==
                s110::SettingsStartupDecision110::
                    LoadExisting &&
            startup.settings.autosave ==
                s110::AutosaveSettings110(),
        "legacy startup loads defaults");
  save = s110::prepare_settings_save110(
      startup, startup.settings, rc::app_registry118());
  check(save.ok() &&
            contains(save.text, "begin autosave\n"),
        "legacy clean save writes block");

  // Refused: malformed autosave block named,
  // defaults run, shutdown never writes over it.
  const std::string malformed = replaced(
      text, "interval_seconds=300", "interval_seconds=4");
  startup = s110::decide_settings_startup110(
      true, "cfg", malformed, rc::app_registry118());
  check(startup.decision ==
                s110::SettingsStartupDecision110::
                    RefusedNamed &&
            contains(startup.status, "file_preserved") &&
            contains(startup.status, "block_autosave"),
        "startup refused malformed autosave named");
  check(contains(s110::prepare_settings_save110(
                     startup, settings,
                     rc::app_registry118())
                     .error,
                 "decision=refused_named"),
        "refused save refused");

  // Real temp file: refused stays byte-identical;
  // seed save then reloads equal.
  const std::filesystem::path dir =
      std::filesystem::current_path() /
      "settings124_test_tmp";
  std::filesystem::create_directories(dir);
  const std::filesystem::path file =
      dir / "shuttleforge_editor_settings.v1.ini";
  check(write_file(file, malformed), "write malformed");
  startup = s110::decide_settings_startup110(
      true, dir.string(), read_file(file),
      rc::app_registry118());
  check(startup.decision ==
            s110::SettingsStartupDecision110::RefusedNamed,
        "real file refused startup");
  check(!s110::prepare_settings_save110(
             startup, settings, rc::app_registry118())
             .ok() &&
            read_file(file) == malformed,
        "refused file byte-identical");
  startup = s110::decide_settings_startup110(
      true, dir.string(), std::nullopt,
      rc::app_registry118());
  save = s110::prepare_settings_save110(
      startup, settings, rc::app_registry118());
  check(save.ok() && write_file(save.path, save.text),
        "seed save written real file");
  startup = s110::decide_settings_startup110(
      true, dir.string(), read_file(file),
      rc::app_registry118());
  check(startup.decision ==
                s110::SettingsStartupDecision110::
                    LoadExisting &&
            startup.settings == settings,
        "real file reload autosave equal");
  std::filesystem::remove_all(dir);
}

void test_bridge() {
  EditorSettings110 settings =
      s111::default_app_settings111();
  as::State123 state;
  (void)as::begin_tracking123(&state);
  check(br::config_from_settings124(settings.autosave) ==
            state.config,
        "default conversion equals live default");

  // Apply settings -> live.
  const EditorSettings110 modified = modified_settings();
  check(br::apply_settings_autosave124(modified, &state)
            .empty() &&
            !state.config.enabled &&
            state.config.interval_s == 300.0 &&
            state.config.max_payload_bytes ==
                16u * 1024 * 1024,
        "apply settings to live");
  // Illegal model: live byte-identical.
  EditorSettings110 illegal = modified;
  illegal.autosave.interval_seconds = 1;
  const as::State123 state_before = state;
  check(contains(br::apply_settings_autosave124(illegal,
                                                &state),
                 "AutosaveIntervalBelowMinRefused") &&
            state == state_before,
        "apply illegal refused live untouched");
  check(contains(br::apply_settings_autosave124(modified,
                                                nullptr),
                 "NullTarget"),
        "apply null refused");

  // Direct set both ends together.
  const std::uint64_t revision = settings.revision;
  s110::AutosaveSettings110 next;
  next.enabled = false;
  next.interval_seconds = 45;
  next.max_payload_bytes = 4096;
  check(br::set_autosave_both124(&settings, &state, next,
                                 rc::app_registry118())
                .empty() &&
            settings.autosave == next &&
            settings.revision == revision + 1 &&
            state.config.interval_s == 45.0 &&
            !state.config.enabled &&
            state.config.max_payload_bytes == 4096,
        "set both commits model and live");
  check(br::set_autosave_both124(&settings, &state, next,
                                 rc::app_registry118())
                .empty() &&
            settings.revision == revision + 1,
        "set both same value no revision bump");
  // Illegal direct set: neither end moves.
  const EditorSettings110 settings_before = settings;
  const as::State123 live_before = state;
  s110::AutosaveSettings110 bad = next;
  bad.max_payload_bytes = 1;
  check(contains(br::set_autosave_both124(
                     &settings, &state, bad,
                     rc::app_registry118()),
                 "AutosavePayloadCapBelowMinRefused") &&
            settings == settings_before &&
            state == live_before,
        "set both illegal neither moves");
  check(contains(br::set_autosave_both124(
                     nullptr, &state, next),
                 "NullTarget"),
        "set both null refused");

  // Live -> settings conversion.
  as::Config123 config;
  config.enabled = false;
  config.interval_s = 90.0;
  config.max_payload_bytes = 2048;
  s110::AutosaveSettings110 converted;
  check(br::settings_from_config124(config, &converted)
                .empty() &&
            !converted.enabled &&
            converted.interval_seconds == 90 &&
            converted.max_payload_bytes == 2048,
        "config to settings whole seconds");
  config.interval_s = 90.5;
  const s110::AutosaveSettings110 converted_before =
      converted;
  check(contains(br::settings_from_config124(config,
                                             &converted),
                 "IntervalNotWholeSecondsRefused") &&
            converted == converted_before,
        "fractional interval refused not rounded");
  config.interval_s = 4.0;
  check(contains(br::settings_from_config124(config,
                                             &converted),
                 "IntervalBelowMinRefused"),
        "live bound refusal named");
  config.interval_s = 90.0;
  config.max_payload_bytes = 512;
  check(contains(br::settings_from_config124(config,
                                             &converted),
                 "PayloadCapBelowMinRefused"),
        "live payload refusal named");
}

void test_copy_atlas() {
  const s110::AutosaveCopy110 en =
      s110::autosave_copy110(i18n::Language::En);
  check(en.section == "Autosave" &&
            en.enabled == "Autosave enabled" &&
            en.interval == "Autosave interval (s)" &&
            en.payload == "Autosave payload cap (KiB)",
        "en autosave copy");
  const s110::AutosaveCopy110 zh =
      s110::autosave_copy110(i18n::Language::ZhCn);
  check(zh.section == "自动保存" &&
            zh.enabled == "启用自动保存" &&
            zh.interval == "自动保存间隔（秒）" &&
            zh.payload == "自动保存上限（KiB）",
        "zh autosave copy");
  check(i18n::authored_autosave_settings_zh_copy106()
                .size() ==
            s110::drawn_zh_autosave_copy110().size(),
        "authored settings copy lockstep size");

  const c112::AppCodepoints112 codepoints =
      c112::app_codepoints112(rc::app_i18n_table118());
  check(codepoints.ok() && codepoints.entries == 114,
        "atlas codepoints over 114 table");
  const auto in_merge = [&codepoints](std::uint32_t cp) {
    return std::binary_search(
        codepoints.merge_codepoints.begin(),
        codepoints.merge_codepoints.end(), cp);
  };
  bool drawn_covered = true;
  std::size_t drawn_cps = 0;
  for (const std::string& text :
       s110::drawn_zh_autosave_copy110()) {
    std::vector<std::uint32_t> cps;
    if (!i18n::decode_utf8(text, &cps).empty())
      drawn_covered = false;
    for (std::uint32_t cp : cps) {
      if (cp < 0x80) continue;
      ++drawn_cps;
      if (!in_merge(cp)) drawn_covered = false;
    }
  }
  check(drawn_covered && drawn_cps > 0,
        "every drawn settings zh codepoint in merge");
  // Ripple counted honestly: merge was 351
  // glyphs at the 123rd cut; the Autosave
  // section zh rows add exactly one new glyph
  // (352 total). 125th cut scoped update: the
  // multidoc tab / confirmation zh copy adds
  // four more glyphs (356 total); the 124th-cut
  // historical record stands.
  check(codepoints.merge_codepoints.size() == 359 /* 126th cut session zh +3 */,
        "atlas merge 356 multidoc zh over 124");
  std::printf(
      "EVIDENCE atlas merge=%zu authored_extra=%zu "
      "drawn_zh_cps=%zu\n",
      codepoints.merge_codepoints.size(),
      codepoints.authored_extra_count, drawn_cps);
  UiContext ui;
  check(ui.init().ok(), "ui init for atlas");
  check(ui.cjk_merged() &&
            ui.cjk_glyph_count() ==
                codepoints.merge_codepoints.size(),
        "ui atlas full merge incl settings copy");
  ui.begin_frame({}, 1280, 800, 1.0f, 1.0f / 60.0f);
  ImFont* font = ImGui::GetFont();
  bool glyphs = font != nullptr;
  for (const std::string& text :
       s110::drawn_zh_autosave_copy110()) {
    std::vector<std::uint32_t> cps;
    if (!i18n::decode_utf8(text, &cps).empty())
      glyphs = false;
    for (std::uint32_t cp : cps) {
      if (cp < 0x80) continue;
      if (font != nullptr &&
          font->FindGlyphNoFallback(
              static_cast<ImWchar>(cp)) == nullptr)
        glyphs = false;
    }
  }
  check(glyphs, "settings zh glyphs resolve no fallback");
  (void)ui.end_frame();
  ui.shutdown();
}

void test_panel_probe() {
  const EditorSettings110 settings = modified_settings();
  const s110::SettingsFrame110 frame =
      s110::render_settings_frame110(
          settings, 1280, 800, rc::app_registry118());
  check(frame.ok(), "panel frame ok");
  check(frame.probe.sections == 5,
        "panel five sections incl autosave");
  check(frame.probe.autosave_title == "Autosave" &&
            !frame.probe.autosave_enabled &&
            frame.probe.autosave_interval_seconds == 300 &&
            frame.probe.autosave_payload_cap_bytes ==
                16ull * 1024 * 1024,
        "probe autosave values en");
  check(frame.probe.autosave_enabled_x1 >
                frame.probe.autosave_enabled_x0 &&
            frame.probe.autosave_interval_x1 >
                frame.probe.autosave_interval_x0 &&
            frame.probe.autosave_payload_x1 >
                frame.probe.autosave_payload_x0 &&
            frame.probe.autosave_enabled_y0 <
                frame.probe.autosave_interval_y0 &&
            frame.probe.autosave_interval_y0 <
                frame.probe.autosave_payload_y0,
        "probe autosave rects ordered");
  check(frame.probe.panel_rows == 68,
        "panel layout rows stay 68");

  EditorSettings110 zh_settings = settings;
  check(s110::set_language110(&zh_settings,
                              i18n::Language::ZhCn,
                              rc::app_registry118())
            .empty(),
        "zh settings");
  const s110::SettingsFrame110 zh_frame =
      s110::render_settings_frame110(
          zh_settings, 1280, 800, rc::app_registry118());
  check(zh_frame.ok() &&
            zh_frame.probe.autosave_title == "自动保存",
        "probe autosave title zh");

  EditorSettings110 illegal = settings;
  illegal.autosave.max_payload_bytes = 1;
  check(!s110::render_settings_frame110(
             illegal, 1280, 800, rc::app_registry118())
             .ok(),
        "illegal autosave frame refused");
}

// CPU rasterizer over draw data sampling the
// atlas RGBA alpha (cut-110/113/118/119 route).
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




void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 800;
  UiContext ui;
  check(ui.init().ok(), "frame ui init");
  const auto capture = [&](const char* name) {
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font = ui.font_pixels(font_w, font_h);
    check(font != nullptr && font_w > 0, "frame font pixels");
    const th::Color bg = th::gray(18);
    const std::vector<std::uint8_t> image = rasterize(
        font, static_cast<int>(font_w),
        static_cast<int>(font_h), bg, width, height);
    check(count_non_clear(image, bg) > 30000, "frame ink");
    write_evidence_png(dir, name, image, width, height);
    return image;
  };
  const auto render_window =
      [&](EditorSettings110* settings,
          s110::SettingsPanelProbe110* probe,
          const std::vector<wf::WindowEvent>& events) {
        i18n::I18nState language = settings->language;
        const s111::LocalizedCopy111 copy =
            s111::build_localized_copy111(
                rc::app_i18n_table118(), &language);
        check(copy.ok(), "frame copy builds");
        const std::map<std::string, std::string> titles =
            copy.panel_titles();
        ui.begin_frame(events,
                       static_cast<std::uint32_t>(width),
                       static_cast<std::uint32_t>(height),
                       1.0f, 1.0f / 60.0f);
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(ImVec2(
            static_cast<float>(width),
            static_cast<float>(height)));
        bool open = true;
        const std::string error =
            s111::render_settings_window111(
                settings, probe,
                copy.panel_title("settings"), &titles,
                &open, rc::app_registry118());
        ImDrawData* draw = ui.end_frame();
        check(draw != nullptr && draw->TotalVtxCount > 0,
              "frame draw data");
        return error;
      };

  // EN settings window: Autosave section with
  // non-default values (disabled, 300 s, 16 MiB).
  EditorSettings110 en_settings = modified_settings();
  s110::SettingsPanelProbe110 en_probe;
  check(render_window(&en_settings, &en_probe, {}).empty() &&
            en_probe.sections == 5 &&
            en_probe.panel_rows == 68 &&
            en_probe.autosave_title == "Autosave" &&
            !en_probe.autosave_enabled &&
            en_probe.autosave_interval_seconds == 300,
        "en settings window autosave section");
  check(en_probe.autosave_enabled_y1 < height &&
            en_probe.autosave_payload_y1 < height,
        "en autosave rows on screen");
  (void)capture("autosave124_en_settings.png");
  std::printf(
      "EVIDENCE en autosave enabled_rect=%.1f,%.1f-%.1f,%.1f "
      "interval=%d payload=%llu\n",
      en_probe.autosave_enabled_x0,
      en_probe.autosave_enabled_y0,
      en_probe.autosave_enabled_x1,
      en_probe.autosave_enabled_y1,
      en_probe.autosave_interval_seconds,
      static_cast<unsigned long long>(
          en_probe.autosave_payload_cap_bytes));

  // Injected click on the enabled checkbox:
  // model toggles, bridge applies to live.
  const float cx = (en_probe.autosave_enabled_x0 +
                    en_probe.autosave_enabled_x1) *
                   0.5f;
  const float cy = (en_probe.autosave_enabled_y0 +
                    en_probe.autosave_enabled_y1) *
                   0.5f;
  s110::SettingsPanelProbe110 click_probe;
  for (int step = 0; step < 3; ++step) {
    std::vector<wf::WindowEvent> events;
    wf::WindowEvent move;
    move.type = wf::WindowEventType::MouseMoved;
    move.mouse_x = cx;
    move.mouse_y = cy;
    events.push_back(move);
    if (step == 1) {
      wf::WindowEvent press;
      press.type = wf::WindowEventType::MouseButtonPressed;
      press.button = wf::MouseButton::Left;
      press.mouse_x = cx;
      press.mouse_y = cy;
      events.push_back(press);
    }
    if (step == 2) {
      wf::WindowEvent release;
      release.type = wf::WindowEventType::MouseButtonReleased;
      release.button = wf::MouseButton::Left;
      release.mouse_x = cx;
      release.mouse_y = cy;
      events.push_back(release);
    }
    (void)render_window(&en_settings, &click_probe, events);
  }
  check(en_settings.autosave.enabled &&
            click_probe.autosave_enabled,
        "injected checkbox click enables autosave");
  as::State123 live;
  check(br::apply_settings_autosave124(en_settings, &live)
                .empty() &&
            live.config.enabled &&
            live.config.interval_s == 300.0 &&
            live.config.max_payload_bytes ==
                16u * 1024 * 1024,
        "clicked model applies to live scheduler");

  // ZH settings window: bilingual Autosave rows.
  EditorSettings110 zh_settings = modified_settings();
  check(s110::set_language110(&zh_settings,
                              i18n::Language::ZhCn,
                              rc::app_registry118())
            .empty(),
        "zh frame settings");
  s110::SettingsPanelProbe110 zh_probe;
  check(render_window(&zh_settings, &zh_probe, {}).empty() &&
            zh_probe.sections == 5 &&
            zh_probe.panel_rows == 68 &&
            zh_probe.autosave_title == "自动保存" &&
            zh_probe.autosave_interval_seconds == 300,
        "zh settings window autosave section");
  check(zh_probe.autosave_payload_y1 < height,
        "zh autosave rows on screen");
  (void)capture("autosave124_zh_settings.png");
  std::printf(
      "EVIDENCE zh autosave title=%s interval=%d\n",
      zh_probe.autosave_title.c_str(),
      zh_probe.autosave_interval_seconds);
  ui.shutdown();
}
}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance124-20261227";
  test_flags_registry();
  test_model_setters();
  test_serialization();
  test_persistence();
  test_bridge();
  test_copy_atlas();
  test_panel_probe();
  test_frames(dir);
  std::printf("editor124 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
