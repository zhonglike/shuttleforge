// Sixty-first cut B group: editor step 11 data layers --
// build/packaging panel data (platform target, Debug/
// Release config, version/output-dir/define validation,
// asset bake list with duplicate-output refusal,
// deterministic manifest text + digest, build plan
// readiness gate), profiler panel data (frame samples
// with per-category slices, category/frame budgets,
// import from wf::diag::FrameProfiler through a zone
// mapping, category/frame statistics, budget overrun
// report), version-control panel data (file status
// enum, staged/diff consistency rules, rename origin,
// conflict kinds and resolution, branch shape, diff
// summary, commit readiness; no git is executed).
// Own main, single TU, header-only. Real-window GUI /
// real build / real profiler capture / real git
// NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_editor61.cpp -o /tmp/t61editor
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "weftforge/editor/editor_build61.h"
#include "weftforge/editor/editor_profiler61.h"
#include "weftforge/editor/editor_vcs61.h"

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

// ---- build ---------------------------------------------------------
namespace bld = wf::editor::build61;

bld::BuildProfile profile(const std::string& id) {
  bld::BuildProfile entry;
  entry.id = id;
  entry.target = bld::PlatformTarget::LinuxX64;
  entry.config = bld::BuildConfig::Debug;
  entry.product_name = "shuttleforge-game";
  entry.version = "1.2.3";
  entry.output_dir = "build/linux-debug";
  return entry;
}
bld::BakeEntry bake(const std::string& id,
                    const std::string& output) {
  bld::BakeEntry entry;
  entry.id = id;
  entry.kind = bld::BakeKind::Texture;
  entry.source_path = "assets/" + id + ".png";
  entry.output_path = output;
  entry.estimated_bytes = 1024;
  return entry;
}
bld::BuildPanel sample_build_panel() {
  bld::BuildPanel panel;
  (void)bld::add_profile(&panel, profile("linux-debug"));
  bld::BuildProfile release = profile("win-release");
  release.target = bld::PlatformTarget::WindowsX64;
  release.config = bld::BuildConfig::Release;
  release.output_dir = "build/win-release";
  release.strip_symbols = true;
  release.include_debug_symbols = false;
  (void)bld::add_profile(&panel, release);
  (void)bld::add_bake_entry(
      &panel, bake("hero", "cooked/textures/hero.wftex"));
  (void)bld::add_bake_entry(
      &panel, bake("level", "cooked/scenes/level.wfscene"));
  (void)bld::set_active_profile(&panel, "linux-debug");
  return panel;
}

void test_profile_validation() {
  check(!bld::kRealWindowVerified && !bld::kRealBuildVerified,
        "build61 not verified flags");
  check(bld::validate_profile(profile("linux-debug")).empty(),
        "valid profile passes");
  bld::BuildProfile entry = profile("bad id");
  check(contains(bld::validate_profile(entry),
                 "BuildProfileIdInvalid"),
        "profile id named");
  entry = profile("linux-debug");
  entry.product_name = "my game";
  check(contains(bld::validate_profile(entry),
                 "BuildProductNameInvalid"),
        "product name with space named");
  entry.product_name = "dir/game";
  check(contains(bld::validate_profile(entry),
                 "BuildProductNameInvalid"),
        "product name with slash named");
  entry = profile("linux-debug");
  entry.version = "1.2";
  std::string err = bld::validate_profile(entry);
  check(contains(err, "BuildVersionInvalid") &&
            contains(err, "id=linux-debug"),
        "two-part version named with id");
  entry.version = "1.2.3.4";
  check(contains(bld::validate_profile(entry),
                 "BuildVersionInvalid"),
        "four-part version named");
  entry.version = "01.2.3";
  check(contains(bld::validate_profile(entry),
                 "BuildVersionInvalid"),
        "leading zero version named");
  entry.version = "1.2.x";
  check(contains(bld::validate_profile(entry),
                 "BuildVersionInvalid"),
        "non-numeric version named");
  entry.version = "0.0.0";
  check(bld::validate_profile(entry).empty(),
        "zero version valid");
  entry = profile("linux-debug");
  entry.output_dir = "/tmp/out";
  check(contains(bld::validate_profile(entry),
                 "BuildOutputDirInvalid"),
        "absolute output dir named");
  entry.output_dir = "../out";
  check(contains(bld::validate_profile(entry),
                 "BuildOutputDirInvalid"),
        "parent output dir named");
  entry.output_dir = "build//out";
  check(contains(bld::validate_profile(entry),
                 "BuildOutputDirInvalid"),
        "empty segment output dir named");
  entry.output_dir = "C:/out";
  check(contains(bld::validate_profile(entry),
                 "BuildOutputDirInvalid"),
        "drive output dir named");
  entry.output_dir = "build\\out";
  check(contains(bld::validate_profile(entry),
                 "BuildOutputDirInvalid"),
        "backslash output dir named");
  entry = profile("linux-debug");
  entry.defines = {"WF_DEBUG", "MAX_PLAYERS=4", "_PRIVATE"};
  check(bld::validate_profile(entry).empty(),
        "defines valid");
  entry.defines = {"9BAD"};
  err = bld::validate_profile(entry);
  check(contains(err, "BuildDefineInvalid") &&
            contains(err, "define=9BAD"),
        "define starting with digit named");
  entry.defines = {"EMPTY="};
  check(contains(bld::validate_profile(entry),
                 "BuildDefineInvalid"),
        "define empty value named");
  entry.defines = {"WF_DEBUG", "WF_DEBUG=1"};
  check(contains(bld::validate_profile(entry),
                 "BuildDefineDuplicate"),
        "duplicate define name named");
  entry = profile("linux-debug");
  for (std::size_t i = 0; i < bld::kMaxDefinesPerProfile + 1;
       ++i)
    entry.defines.push_back("D" + std::to_string(i));
  check(contains(bld::validate_profile(entry),
                 "BuildDefineCountInvalid"),
        "define cap named");
  entry = profile("win-release");
  entry.config = bld::BuildConfig::Release;
  entry.development_build = true;
  check(contains(bld::validate_profile(entry),
                 "BuildDevelopmentInRelease"),
        "development build in release named");
  entry.config = bld::BuildConfig::Debug;
  check(bld::validate_profile(entry).empty(),
        "development build in debug valid");
  entry = profile("linux-debug");
  entry.strip_symbols = true;
  check(contains(bld::validate_profile(entry),
                 "BuildStripSymbolsInDebug"),
        "strip symbols in debug named");
  entry.config = bld::BuildConfig::Release;
  check(bld::validate_profile(entry).empty(),
        "strip symbols in release valid");
  check(std::string(bld::platform_target_name(
            bld::PlatformTarget::MacOSArm64)) == "macos-arm64" &&
            std::string(bld::build_config_name(
                bld::BuildConfig::Release)) == "release" &&
            std::string(bld::bake_kind_name(
                bld::BakeKind::Shader)) == "shader",
        "build enum names stable");
  check(bld::platform_is_mobile(
            bld::PlatformTarget::AndroidArm64) &&
            bld::platform_is_mobile(
                bld::PlatformTarget::IOSArm64) &&
            !bld::platform_is_mobile(
                bld::PlatformTarget::LinuxX64),
        "mobile platform classification");
}

void test_bake_entry_validation() {
  check(bld::validate_bake_entry(
            bake("hero", "cooked/hero.wftex"))
            .empty(),
        "valid bake entry passes");
  bld::BakeEntry entry = bake("hero", "cooked/hero.wftex");
  entry.source_path = "/abs/hero.png";
  check(contains(bld::validate_bake_entry(entry),
                 "BuildBakeSourcePathInvalid"),
        "absolute source path named");
  entry = bake("hero", "cooked/hero.wftex");
  entry.output_path = "cooked/../hero.wftex";
  check(contains(bld::validate_bake_entry(entry),
                 "BuildBakeOutputPathInvalid"),
        "parent output path named");
  entry = bake("hero", "assets/hero.png");
  check(contains(bld::validate_bake_entry(entry),
                 "BuildBakePathSame"),
        "source equals output named");
  entry = bake("hero", "cooked/hero");
  check(contains(bld::validate_bake_entry(entry),
                 "BuildBakeOutputExtensionMissing"),
        "output without extension named");
  entry = bake("hero", "cooked.v1/hero");
  check(contains(bld::validate_bake_entry(entry),
                 "BuildBakeOutputExtensionMissing"),
        "dot only in directory named");
  entry = bake("hero", "cooked/hero.wftex");
  entry.compression_level = bld::kMaxCompressionLevel + 1;
  std::string err = bld::validate_bake_entry(entry);
  check(contains(err, "BuildBakeCompressionOutOfRange") &&
            contains(err, "id=hero"),
        "compression over cap named with id");
  entry.compression_level = 0;
  check(bld::validate_bake_entry(entry).empty(),
        "compression zero valid");
  entry.estimated_bytes = bld::kMaxEstimatedBytes + 1;
  check(contains(bld::validate_bake_entry(entry),
                 "BuildBakeSizeOutOfRange"),
        "estimated size over cap named");
}

void test_build_panel_transactions() {
  bld::BuildPanel panel = sample_build_panel();
  check(bld::validate_panel(panel).empty() &&
            panel.profiles.size() == 2 &&
            panel.bake_entries.size() == 2 &&
            panel.find_profile("win-release") != nullptr &&
            panel.find_bake_entry("ghost") == nullptr,
        "sample build panel valid, find works");
  const bld::BuildPanel snapshot = panel;
  check(contains(bld::add_profile(&panel, profile("linux-debug")),
                 "BuildProfileIdDuplicate") &&
            panel == snapshot,
        "duplicate profile refused, untouched");
  check(contains(bld::add_bake_entry(
                     &panel, bake("hero", "cooked/other.wftex")),
                 "BuildBakeIdDuplicate") &&
            panel == snapshot,
        "duplicate bake id refused, untouched");
  const std::string dup_output = bld::add_bake_entry(
      &panel, bake("villain", "cooked/textures/hero.wftex"));
  check(contains(dup_output, "BuildBakeOutputDuplicate") &&
            contains(dup_output, "entries=hero,villain") &&
            panel == snapshot,
        "duplicate bake output named with entries, untouched");
  bld::BuildProfile broken = profile("linux-debug");
  broken.version = "x";
  check(contains(bld::update_profile(&panel, broken),
                 "BuildVersionInvalid") &&
            panel == snapshot,
        "invalid profile update refused, untouched");
  check(contains(bld::update_profile(&panel, profile("ghost")),
                 "BuildProfileUnknown") &&
            panel == snapshot,
        "update unknown profile named, untouched");
  check(contains(bld::remove_profile(&panel, "linux-debug"),
                 "BuildProfileActive") &&
            panel == snapshot,
        "remove active profile named, untouched");
  check(contains(bld::set_active_profile(&panel, "ghost"),
                 "BuildProfileUnknown") &&
            panel == snapshot,
        "set active unknown named, untouched");
  check(bld::set_active_profile(&panel, "win-release").empty() &&
            bld::remove_profile(&panel, "linux-debug").empty() &&
            panel.profiles.size() == 1,
        "switch active then remove");
  check(bld::set_active_profile(&panel, "").empty() &&
            panel.active_profile_id.empty(),
        "clear active profile");
  check(contains(bld::remove_bake_entry(&panel, "ghost"),
                 "BuildBakeUnknown"),
        "remove unknown bake named");
  // Caps are named before per-entry checks.
  bld::BuildPanel huge;
  for (std::size_t i = 0; i < bld::kMaxProfiles + 1; ++i)
    huge.profiles.push_back(profile("p_" + std::to_string(i)));
  check(contains(bld::validate_panel(huge),
                 "BuildProfileCountInvalid"),
        "profile cap named");
  bld::BuildPanel dangling;
  dangling.active_profile_id = "ghost";
  check(contains(bld::validate_panel(dangling),
                 "BuildActiveProfileDangling"),
        "dangling active profile named");
}

void test_build_manifest_and_plan() {
  bld::BuildPanel panel = sample_build_panel();
  const bld::ManifestResult manifest = bld::bake_manifest(panel);
  check(manifest.ok() &&
            contains(manifest.text,
                     "shuttleforge-bake-manifest") &&
            contains(manifest.text, "target=linux-x64") &&
            contains(manifest.text, "config=debug") &&
            manifest.digest.size() == 16,
        "manifest header and digest shape");
  // Sorted by output path: scenes before textures.
  check(manifest.text.find("cooked/scenes/level.wfscene") <
            manifest.text.find("cooked/textures/hero.wftex"),
        "manifest entries sorted by output path");
  check(contains(manifest.text, "entries=2") &&
            contains(manifest.text,
                     "total_estimated_bytes=2048"),
        "manifest totals");
  // Insertion order does not change the digest.
  bld::BuildPanel reordered;
  (void)bld::add_profile(&reordered, profile("linux-debug"));
  (void)bld::add_bake_entry(
      &reordered, bake("level", "cooked/scenes/level.wfscene"));
  (void)bld::add_bake_entry(
      &reordered, bake("hero", "cooked/textures/hero.wftex"));
  (void)bld::set_active_profile(&reordered, "linux-debug");
  check(bld::bake_manifest(reordered).digest == manifest.digest &&
            bld::bake_manifest(reordered).text == manifest.text,
        "manifest deterministic across insertion order");
  // A changed field changes the digest.
  bld::BakeEntry bigger = bake("hero", "cooked/textures/hero.wftex");
  bigger.estimated_bytes = 2048;
  check(bld::update_bake_entry(&panel, bigger).empty() &&
            bld::bake_manifest(panel).digest != manifest.digest,
        "manifest digest reacts to size change");
  // Disabled entries are excluded from manifest + totals.
  bld::BakeEntry disabled =
      bake("level", "cooked/scenes/level.wfscene");
  disabled.enabled = false;
  check(bld::update_bake_entry(&panel, disabled).empty() &&
            bld::enabled_bake_count(panel) == 1 &&
            bld::total_estimated_bytes(panel) == 2048 &&
            contains(bld::bake_manifest(panel).text,
                     "entries=1"),
        "disabled bake excluded");
  // No active profile: manifest and plan refused by name.
  bld::BuildPanel idle = sample_build_panel();
  (void)bld::set_active_profile(&idle, "");
  check(contains(bld::bake_manifest(idle).error,
                 "BuildNoActiveProfile") &&
            contains(bld::build_plan(idle).error,
                 "BuildNoActiveProfile"),
        "no active profile named");
  // Active but nothing enabled: plan refused, manifest ok.
  bld::BuildPanel empty_bake;
  (void)bld::add_profile(&empty_bake, profile("linux-debug"));
  (void)bld::set_active_profile(&empty_bake, "linux-debug");
  check(bld::bake_manifest(empty_bake).ok() &&
            contains(bld::build_plan(empty_bake).error,
                 "BuildNoEnabledBakeEntries"),
        "no enabled bake entries named for plan");
  // Plan steps for debug and release profiles.
  const bld::BuildPlan plan =
      bld::build_plan(sample_build_panel());
  check(plan.ok() && plan.steps.size() == 5 &&
            plan.steps[0] == "validate" &&
            plan.steps[1] == "bake:2" &&
            plan.steps[2] == "compile:linux-x64:debug" &&
            plan.steps[4] == "package:build/linux-debug" &&
            plan.manifest_digest == manifest.digest,
        "debug build plan steps");
  bld::BuildPanel release_panel = sample_build_panel();
  (void)bld::set_active_profile(&release_panel, "win-release");
  const bld::BuildPlan release_plan =
      bld::build_plan(release_panel);
  check(release_plan.ok() && release_plan.steps.size() == 6 &&
            release_plan.steps[2] ==
                "compile:windows-x64:release" &&
            release_plan.steps[4] == "strip-symbols",
        "release plan inserts strip step");
  check(contains(bld::describe_panel(panel), "NOT_VERIFIED") &&
            contains(bld::describe_panel(panel), "profiles=2"),
        "build describe carries NOT_VERIFIED");
}

// ---- profiler ------------------------------------------------------
namespace prof = wf::editor::profiler61;

prof::FrameSample frame(std::uint64_t index, double frame_ms,
                        double cpu_ms, double gpu_ms) {
  prof::FrameSample sample;
  sample.index = index;
  sample.frame_ms = frame_ms;
  sample.categories = {{prof::Category::Cpu, cpu_ms},
                       {prof::Category::Gpu, gpu_ms}};
  return sample;
}
prof::ProfilerPanel sample_profiler_panel() {
  prof::ProfilerPanel panel;
  (void)prof::set_frame_budget(&panel, 16.7);
  (void)prof::set_budget(
      &panel, {prof::Category::Cpu, 8.0});
  (void)prof::set_budget(
      &panel, {prof::Category::Gpu, 12.0});
  (void)prof::add_sample(&panel, frame(0, 10.0, 4.0, 5.0));
  (void)prof::add_sample(&panel, frame(1, 20.0, 12.0, 6.0));
  (void)prof::add_sample(&panel, frame(2, 12.0, 6.0, 5.0));
  (void)prof::add_sample(&panel, frame(3, 30.0, 14.0, 10.0));
  return panel;
}

void test_sample_validation() {
  check(!prof::kRealWindowVerified &&
            !prof::kRealCaptureVerified,
        "profiler61 not verified flags");
  check(prof::validate_sample(frame(0, 10.0, 4.0, 5.0)).empty(),
        "valid sample passes");
  prof::FrameSample sample = frame(7, -1.0, 0.0, 0.0);
  std::string err = prof::validate_sample(sample);
  check(contains(err, "ProfilerFrameTimeOutOfRange") &&
            contains(err, "frame=7"),
        "negative frame time named with frame");
  sample = frame(7, kNan, 0.0, 0.0);
  check(contains(prof::validate_sample(sample),
                 "ProfilerFrameTimeNotFinite"),
        "NaN frame time named");
  sample = frame(7, prof::kMaxFrameMs + 1.0, 0.0, 0.0);
  check(contains(prof::validate_sample(sample),
                 "ProfilerFrameTimeOutOfRange"),
        "frame time over cap named");
  sample = frame(7, 10.0, -0.5, 5.0);
  err = prof::validate_sample(sample);
  check(contains(err, "ProfilerCategoryTimeOutOfRange") &&
            contains(err, "category=cpu"),
        "negative category time named with category");
  sample = frame(7, 10.0, kInf, 5.0);
  check(contains(prof::validate_sample(sample),
                 "ProfilerCategoryTimeNotFinite"),
        "inf category time named");
  sample = frame(7, 10.0, 8.0, 5.0);  // sum 13 > frame 10
  err = prof::validate_sample(sample);
  check(contains(err, "ProfilerCategorySumExceedsFrame") &&
            contains(err, "frame=7"),
        "category sum over frame named");
  sample = frame(7, 10.0, 6.0, 4.0);  // sum == frame: exact fit
  check(prof::validate_sample(sample).empty(),
        "category sum equal to frame valid");
  sample.categories.push_back({prof::Category::Cpu, 0.0});
  check(contains(prof::validate_sample(sample),
                 "ProfilerCategoryDuplicate"),
        "duplicate category named");
  prof::FrameSample many;
  many.index = 1;
  many.frame_ms = 100.0;
  for (std::size_t i = 0;
       i < prof::kMaxCategoriesPerFrame + 1; ++i)
    many.categories.push_back(
        {static_cast<prof::Category>(i % prof::kCategoryCount),
         0.0});
  check(contains(prof::validate_sample(many),
                 "ProfilerCategoryCountInvalid"),
        "category count cap named");
  check(std::string(prof::category_name(prof::Category::Ui)) ==
            "ui",
        "category name stable");
}

void test_profiler_panel_transactions() {
  prof::ProfilerPanel panel = sample_profiler_panel();
  check(prof::validate_panel(panel).empty() &&
            panel.samples.size() == 4 &&
            panel.find_budget(prof::Category::Cpu) != nullptr &&
            panel.find_budget(prof::Category::Audio) == nullptr,
        "sample profiler panel valid, find works");
  const prof::ProfilerPanel snapshot = panel;
  check(contains(prof::add_sample(&panel,
                                  frame(3, 10.0, 4.0, 5.0)),
                 "ProfilerFrameIndexNotIncreasing") &&
            panel == snapshot,
        "repeated frame index refused, untouched");
  check(contains(prof::add_sample(&panel,
                                  frame(2, 10.0, 4.0, 5.0)),
                 "ProfilerFrameIndexNotIncreasing") &&
            panel == snapshot,
        "backwards frame index refused, untouched");
  check(prof::add_sample(&panel, frame(10, 10.0, 4.0, 5.0))
                .empty() &&
            panel.samples.size() == 5,
        "index gap allowed");
  panel = snapshot;
  check(contains(prof::set_budget(
                     &panel, {prof::Category::Cpu, 0.0}),
                 "ProfilerBudgetOutOfRange") &&
            panel == snapshot,
        "zero budget refused, untouched");
  check(contains(prof::set_budget(
                     &panel, {prof::Category::Cpu, kNan}),
                 "ProfilerBudgetNotFinite") &&
            panel == snapshot,
        "NaN budget refused, untouched");
  check(contains(prof::set_budget(
                     &panel,
                     {prof::Category::Cpu,
                      prof::kMaxBudgetMs + 1.0}),
                 "ProfilerBudgetOutOfRange") &&
            panel == snapshot,
        "budget over cap refused, untouched");
  check(prof::set_budget(&panel, {prof::Category::Cpu, 9.0})
                .empty() &&
            panel.find_budget(prof::Category::Cpu)->budget_ms ==
                9.0 &&
            panel.budgets.size() == 2,
        "set budget replaces in place");
  check(contains(prof::remove_budget(&panel,
                                     prof::Category::Audio),
                 "ProfilerBudgetUnknown"),
        "remove unknown budget named");
  check(prof::remove_budget(&panel, prof::Category::Gpu)
                .empty() &&
            panel.budgets.size() == 1,
        "remove budget lands");
  panel = snapshot;
  check(contains(prof::set_frame_budget(&panel, -1.0),
                 "ProfilerFrameBudgetOutOfRange") &&
            panel == snapshot,
        "negative frame budget refused, untouched");
  check(contains(prof::set_frame_budget(&panel, kInf),
                 "ProfilerFrameBudgetNotFinite") &&
            panel == snapshot,
        "inf frame budget refused, untouched");
  check(prof::set_frame_budget(&panel, 0.0).empty() &&
            panel.frame_budget_ms == 0.0,
        "frame budget zero means unset");
  // Duplicate budgets in a directly built panel.
  prof::ProfilerPanel dup;
  dup.budgets = {{prof::Category::Cpu, 8.0},
                 {prof::Category::Cpu, 9.0}};
  check(contains(prof::validate_panel(dup),
                 "ProfilerBudgetDuplicate"),
        "duplicate budget named");
  prof::clear_samples(&panel);
  check(panel.samples.empty() && panel.budgets.size() == 2,
        "clear samples keeps budgets");
}

void test_profiler_import() {
  wf::diag::FrameProfiler core;
  core.set_manual_time_us(0.0);
  core.begin_frame();
  core.begin_scope("update");
  core.advance_manual_us(4000.0);
  core.end_scope();
  core.begin_scope("draw");
  core.advance_manual_us(5000.0);
  core.end_scope();
  core.end_frame(10.0);
  core.begin_frame();
  core.begin_scope("update");
  core.advance_manual_us(6000.0);
  core.end_scope();
  core.begin_scope("physics_step");
  core.advance_manual_us(2000.0);
  core.end_scope();
  core.end_frame(12.0);
  const prof::ZoneCategoryMap mapping = {
      {"update", prof::Category::Cpu},
      {"draw", prof::Category::Render},
      {"physics_step", prof::Category::Physics}};
  prof::ProfilerPanel panel;
  std::size_t imported = 0;
  check(prof::import_profiler(&panel, core, mapping, &imported)
                .empty() &&
            imported == 2 && panel.samples.size() == 2,
        "import core profiler frames");
  check(panel.samples[0].index == 0 &&
            near(panel.samples[0].frame_ms, 10.0) &&
            panel.samples[0].find_category(
                prof::Category::Cpu) != nullptr &&
            near(panel.samples[0]
                     .find_category(prof::Category::Cpu)
                     ->ms,
                 4.0) &&
            near(panel.samples[0]
                     .find_category(prof::Category::Render)
                     ->ms,
                 5.0),
        "imported zones mapped to categories in ms");
  check(panel.samples[1].find_category(
            prof::Category::Physics) != nullptr &&
            near(panel.samples[1]
                     .find_category(prof::Category::Physics)
                     ->ms,
                 2.0),
        "second frame physics imported");
  // Unmapped zone: refused by name, panel untouched.
  const prof::ZoneCategoryMap partial = {
      {"update", prof::Category::Cpu}};
  prof::ProfilerPanel refused;
  const std::string err =
      prof::import_profiler(&refused, core, partial);
  check(contains(err, "ProfilerZoneUnmapped") &&
            contains(err, "zone=draw") &&
            refused.samples.empty(),
        "unmapped zone named, import all-or-nothing");
  // Duplicate / empty mapping entries named.
  const prof::ZoneCategoryMap dup_map = {
      {"update", prof::Category::Cpu},
      {"update", prof::Category::Script}};
  check(contains(
            prof::import_profiler(&refused, core, dup_map),
            "ProfilerZoneMappingDuplicate") &&
            refused.samples.empty(),
        "duplicate mapping named, untouched");
  const prof::ZoneCategoryMap empty_map = {
      {"", prof::Category::Cpu}};
  check(contains(
            prof::import_profiler(&refused, core, empty_map),
            "ProfilerZoneMappingInvalid"),
        "empty mapping zone named");
  // Two zones into one category are summed.
  wf::diag::FrameSummary summary;
  summary.index = 42;
  summary.frame_ms = 10.0;
  summary.zone_total_ms["update"] = 3.0;
  summary.zone_total_ms["script_tick"] = 2.0;
  const prof::ZoneCategoryMap merge_map = {
      {"update", prof::Category::Cpu},
      {"script_tick", prof::Category::Cpu}};
  const prof::ImportResult merged =
      prof::import_frame_summary(summary, merge_map);
  check(merged.ok() && merged.sample.categories.size() == 1 &&
            near(merged.sample.categories[0].ms, 5.0),
        "zones sharing a category summed");
  // Zone sum over the frame is refused on import too.
  summary.zone_total_ms["update"] = 9.0;
  check(contains(
            prof::import_frame_summary(summary, merge_map).error,
            "ProfilerCategorySumExceedsFrame"),
        "import category sum over frame named");
}

void test_profiler_stats_and_budgets() {
  const prof::ProfilerPanel panel = sample_profiler_panel();
  const prof::FrameStats frames = prof::frame_stats(panel);
  check(frames.frames == 4 && near(frames.min_ms, 10.0) &&
            near(frames.max_ms, 30.0) &&
            near(frames.avg_ms, 18.0) &&
            frames.worst_frame_index == 3,
        "frame stats min/max/avg/worst");
  check(near(frames.p50_ms, 16.0) && frames.p95_ms > 28.0 &&
            frames.p99_ms > frames.p95_ms,
        "frame percentiles ordered");
  const std::vector<prof::CategoryStats> stats =
      prof::category_stats(panel);
  check(stats.size() == 2 &&
            stats[0].category == prof::Category::Cpu &&
            stats[1].category == prof::Category::Gpu,
        "category stats in enum order");
  check(stats[0].frames_present == 4 &&
            near(stats[0].min_ms, 4.0) &&
            near(stats[0].max_ms, 14.0) &&
            near(stats[0].avg_ms, 9.0) &&
            near(stats[0].budget_ms, 8.0) &&
            stats[0].over_budget,
        "cpu stats with budget overrun");
  check(near(stats[1].avg_ms, 6.5) &&
            near(stats[1].budget_ms, 12.0) &&
            !stats[1].over_budget,
        "gpu stats within budget");
  check(stats[0].mean_share > 0.4 && stats[0].mean_share < 0.6,
        "cpu mean share of frame");
  const prof::BudgetReport report = prof::budget_report(panel);
  check(report.any_overrun() &&
            report.over_budget_categories.size() == 1 &&
            report.over_budget_categories[0] ==
                prof::Category::Cpu,
        "budget report lists cpu only");
  check(report.frames_over_frame_budget == 2,
        "frames over frame budget counted");
  check(report.frames_over_category_budget.size() == 2 &&
            report.frames_over_category_budget[0].first ==
                prof::Category::Cpu &&
            report.frames_over_category_budget[0].second == 2 &&
            report.frames_over_category_budget[1].second == 0,
        "per-category over-budget frame counts");
  // No budgets set: no overruns, budget sentinel -1.
  prof::ProfilerPanel bare;
  (void)prof::add_sample(&bare, frame(0, 50.0, 40.0, 5.0));
  const std::vector<prof::CategoryStats> bare_stats =
      prof::category_stats(bare);
  check(bare_stats[0].budget_ms == -1.0 &&
            !bare_stats[0].over_budget &&
            !prof::budget_report(bare).any_overrun(),
        "unbudgeted categories never overrun");
  // Empty panel stats are zeroed, not NaN.
  const prof::ProfilerPanel empty;
  const prof::FrameStats empty_frames = prof::frame_stats(empty);
  check(empty_frames.frames == 0 &&
            empty_frames.avg_ms == 0.0 &&
            prof::category_stats(empty).empty(),
        "empty panel stats zeroed");
  // Absent category does not count as a zero frame.
  prof::ProfilerPanel sparse;
  (void)prof::add_sample(&sparse, frame(0, 10.0, 4.0, 5.0));
  prof::FrameSample cpu_only;
  cpu_only.index = 1;
  cpu_only.frame_ms = 8.0;
  cpu_only.categories = {{prof::Category::Cpu, 8.0}};
  (void)prof::add_sample(&sparse, cpu_only);
  const std::vector<prof::CategoryStats> sparse_stats =
      prof::category_stats(sparse);
  check(sparse_stats[1].category == prof::Category::Gpu &&
            sparse_stats[1].frames_present == 1 &&
            near(sparse_stats[1].avg_ms, 5.0),
        "absent category not averaged as zero");
  check(contains(prof::describe_panel(panel), "NOT_VERIFIED") &&
            contains(prof::describe_panel(panel), "samples=4"),
        "profiler describe carries NOT_VERIFIED");
}

// ---- vcs -----------------------------------------------------------
namespace vcs = wf::editor::vcs61;

vcs::VcsEntry entry(const std::string& path,
                    vcs::FileStatus status, bool staged = false,
                    std::uint32_t additions = 0,
                    std::uint32_t deletions = 0) {
  vcs::VcsEntry result;
  result.path = path;
  result.status = status;
  result.staged = staged;
  result.additions = additions;
  result.deletions = deletions;
  return result;
}
vcs::VcsPanel sample_vcs_panel() {
  vcs::VcsPanel panel;
  (void)vcs::set_branch(&panel, "main", 2, 1);
  (void)vcs::add_entry(&panel, entry("src/main.cpp",
                                     vcs::FileStatus::Modified,
                                     true, 10, 3));
  (void)vcs::add_entry(&panel, entry("src/new.h",
                                     vcs::FileStatus::Added,
                                     true, 40, 0));
  (void)vcs::add_entry(&panel, entry("notes.txt",
                                     vcs::FileStatus::Untracked,
                                     false, 5, 0));
  (void)vcs::add_entry(&panel, entry("build.log",
                                     vcs::FileStatus::Ignored));
  vcs::VcsEntry renamed = entry("src/renamed.cpp",
                                vcs::FileStatus::Renamed, true,
                                1, 1);
  renamed.old_path = "src/old.cpp";
  (void)vcs::add_entry(&panel, renamed);
  return panel;
}

void test_entry_validation() {
  check(!vcs::kRealWindowVerified && !vcs::kRealGitVerified,
        "vcs61 not verified flags");
  check(vcs::validate_entry(entry("src/main.cpp",
                                  vcs::FileStatus::Modified,
                                  true, 10, 3))
            .empty(),
        "valid modified entry passes");
  check(contains(vcs::validate_entry(entry(
                     "/abs/path.cpp", vcs::FileStatus::Modified)),
                 "VcsPathInvalid"),
        "absolute path named");
  check(contains(vcs::validate_entry(entry(
                     "src/../secret", vcs::FileStatus::Modified)),
                 "VcsPathInvalid"),
        "parent segment path named");
  check(contains(vcs::validate_entry(entry(
                     "src\\main.cpp", vcs::FileStatus::Modified)),
                 "VcsPathInvalid"),
        "backslash path named");
  check(contains(vcs::validate_entry(entry(
                     "src/", vcs::FileStatus::Modified)),
                 "VcsPathInvalid"),
        "trailing slash path named");
  vcs::VcsEntry bad = entry("src/main.cpp",
                            vcs::FileStatus::Modified, false,
                            vcs::kMaxLineCount + 1, 0);
  std::string err = vcs::validate_entry(bad);
  check(contains(err, "VcsAdditionsOutOfRange") &&
            contains(err, "path=src/main.cpp"),
        "additions over cap named with path");
  bad = entry("src/main.cpp", vcs::FileStatus::Modified, false,
              0, vcs::kMaxLineCount + 1);
  check(contains(vcs::validate_entry(bad),
                 "VcsDeletionsOutOfRange"),
        "deletions over cap named");
  // Status/diff consistency rules.
  check(contains(vcs::validate_entry(entry(
                     "a.txt", vcs::FileStatus::Unmodified, true)),
                 "VcsUnmodifiedStaged"),
        "staged unmodified named");
  check(contains(vcs::validate_entry(entry(
                     "a.txt", vcs::FileStatus::Unmodified, false,
                     1, 0)),
                 "VcsUnmodifiedDiffNonZero"),
        "unmodified with diff named");
  check(contains(vcs::validate_entry(entry(
                     "a.txt", vcs::FileStatus::Untracked, true)),
                 "VcsUntrackedStaged"),
        "staged untracked named");
  check(contains(vcs::validate_entry(entry(
                     "a.txt", vcs::FileStatus::Ignored, true)),
                 "VcsIgnoredStaged"),
        "staged ignored named");
  check(contains(vcs::validate_entry(entry(
                     "a.txt", vcs::FileStatus::Ignored, false, 3,
                     0)),
                 "VcsIgnoredDiffNonZero"),
        "ignored with diff named");
  check(contains(vcs::validate_entry(entry(
                     "a.txt", vcs::FileStatus::Added, true, 5, 2)),
                 "VcsAddedDeletionsNonZero"),
        "added with deletions named");
  check(contains(vcs::validate_entry(entry(
                     "a.txt", vcs::FileStatus::Deleted, true, 2,
                     5)),
                 "VcsDeletedAdditionsNonZero"),
        "deleted with additions named");
  check(vcs::validate_entry(entry("a.txt",
                                  vcs::FileStatus::Deleted, true,
                                  0, 5))
            .empty(),
        "deleted with only deletions valid");
  // Rename/copy origin rules.
  vcs::VcsEntry renamed =
      entry("src/new.cpp", vcs::FileStatus::Renamed, true);
  check(contains(vcs::validate_entry(renamed),
                 "VcsOldPathInvalid"),
        "rename without origin named");
  renamed.old_path = "src/new.cpp";
  check(contains(vcs::validate_entry(renamed),
                 "VcsOldPathSame"),
        "rename origin equals path named");
  renamed.old_path = "src/old.cpp";
  check(vcs::validate_entry(renamed).empty(),
        "rename with origin valid");
  vcs::VcsEntry modified = entry("src/main.cpp",
                                 vcs::FileStatus::Modified, true,
                                 1, 1);
  modified.old_path = "src/old.cpp";
  check(contains(vcs::validate_entry(modified),
                 "VcsOldPathUnexpected"),
        "modified with origin named");
  // Conflict kind rules.
  vcs::VcsEntry conflicted =
      entry("src/main.cpp", vcs::FileStatus::Conflicted);
  check(contains(vcs::validate_entry(conflicted),
                 "VcsConflictKindMissing"),
        "conflicted without kind named");
  conflicted.conflict = vcs::ConflictKind::BothModified;
  check(vcs::validate_entry(conflicted).empty(),
        "conflicted with kind valid");
  modified.old_path.clear();
  modified.conflict = vcs::ConflictKind::BothAdded;
  check(contains(vcs::validate_entry(modified),
                 "VcsConflictKindUnexpected"),
        "non-conflicted with kind named");
  check(std::string(vcs::file_status_name(
            vcs::FileStatus::TypeChanged)) == "type-changed" &&
            std::string(vcs::conflict_kind_name(
                vcs::ConflictKind::DeletedByThem)) ==
                "deleted-by-them",
        "vcs enum names stable");
}

void test_vcs_panel_transactions() {
  vcs::VcsPanel panel = sample_vcs_panel();
  check(vcs::validate_panel(panel).empty() &&
            panel.entries.size() == 5 && !panel.detached() &&
            panel.find_entry("src/main.cpp") != nullptr &&
            panel.find_entry("ghost.txt") == nullptr,
        "sample vcs panel valid, find works");
  const vcs::VcsPanel snapshot = panel;
  check(contains(vcs::add_entry(&panel,
                                entry("src/main.cpp",
                                      vcs::FileStatus::Modified)),
                 "VcsPathDuplicate") &&
            panel == snapshot,
        "duplicate path refused, untouched");
  check(contains(vcs::add_entry(&panel,
                                entry("src/old.cpp",
                                      vcs::FileStatus::Modified)),
                 "VcsOldPathStillPresent") &&
            panel == snapshot,
        "rename origin still present refused, untouched");
  check(contains(vcs::update_entry(&panel,
                                   entry("ghost.txt",
                                         vcs::FileStatus::Modified)),
                 "VcsPathUnknown") &&
            panel == snapshot,
        "update unknown path named, untouched");
  check(contains(vcs::set_staged(&panel, "notes.txt", true),
                 "VcsUntrackedStaged") &&
            panel == snapshot,
        "stage untracked refused, untouched");
  check(vcs::set_staged(&panel, "src/main.cpp", false).empty() &&
            !panel.find_entry("src/main.cpp")->staged,
        "unstage lands");
  panel = snapshot;
  check(contains(vcs::mark_resolved(&panel, "src/main.cpp"),
                 "VcsNotConflicted") &&
            panel == snapshot,
        "resolve non-conflicted named, untouched");
  check(contains(vcs::mark_resolved(&panel, "ghost.txt"),
                 "VcsPathUnknown") &&
            panel == snapshot,
        "resolve unknown named, untouched");
  check(contains(vcs::remove_entry(&panel, "ghost.txt"),
                 "VcsPathUnknown") &&
            panel == snapshot,
        "remove unknown named, untouched");
  check(vcs::remove_entry(&panel, "notes.txt").empty() &&
            panel.entries.size() == 4,
        "remove entry lands");
  // Branch shape.
  panel = snapshot;
  check(contains(vcs::set_branch(&panel, "bad branch", 0, 0),
                 "VcsBranchInvalid") &&
            panel == snapshot,
        "branch with space refused, untouched");
  check(contains(vcs::set_branch(&panel, "feat..x", 0, 0),
                 "VcsBranchInvalid"),
        "branch with dotdot named");
  check(contains(vcs::set_branch(&panel, "-flag", 0, 0),
                 "VcsBranchInvalid"),
        "branch leading dash named");
  check(contains(vcs::set_branch(&panel, "release.lock", 0, 0),
                 "VcsBranchInvalid"),
        "branch lock suffix named");
  check(vcs::set_branch(&panel, "feature/editor-61", 0, 0)
                .empty() &&
            panel.branch == "feature/editor-61",
        "slashed branch valid");
  check(contains(vcs::set_branch(&panel, "main",
                                 vcs::kMaxAheadBehind + 1, 0),
                 "VcsAheadOutOfRange"),
        "ahead over cap named");
  check(contains(vcs::set_branch(&panel, "main", 0,
                                 vcs::kMaxAheadBehind + 1),
                 "VcsBehindOutOfRange"),
        "behind over cap named");
  check(vcs::set_branch(&panel, "", 0, 0).empty() &&
            panel.detached(),
        "empty branch is detached head");
}

void test_vcs_summary_and_readiness() {
  vcs::VcsPanel panel = sample_vcs_panel();
  const vcs::DiffSummary summary = vcs::diff_summary(panel);
  check(summary.total_entries == 5 && summary.dirty == 4 &&
            summary.staged == 3 && !summary.clean(),
        "summary dirty/staged counts");
  check(summary.count(vcs::FileStatus::Modified) == 1 &&
            summary.count(vcs::FileStatus::Added) == 1 &&
            summary.count(vcs::FileStatus::Renamed) == 1 &&
            summary.count(vcs::FileStatus::Untracked) == 1 &&
            summary.count(vcs::FileStatus::Ignored) == 1 &&
            summary.count(vcs::FileStatus::Conflicted) == 0,
        "summary per-status counts");
  check(summary.additions == 56 && summary.deletions == 4 &&
            summary.staged_additions == 51 &&
            summary.staged_deletions == 4,
        "summary diff totals");
  check(vcs::commit_readiness(panel).empty(),
        "staged clean panel ready to commit");
  // Conflicts block, paths listed sorted; resolving unblocks.
  vcs::VcsEntry conflict_b =
      entry("src/zeta.cpp", vcs::FileStatus::Conflicted, false,
            2, 2);
  conflict_b.conflict = vcs::ConflictKind::BothModified;
  vcs::VcsEntry conflict_a =
      entry("src/alpha.cpp", vcs::FileStatus::Conflicted, false,
            1, 1);
  conflict_a.conflict = vcs::ConflictKind::BothAdded;
  check(vcs::add_entry(&panel, conflict_b).empty() &&
            vcs::add_entry(&panel, conflict_a).empty(),
        "conflicted entries added");
  const vcs::DiffSummary conflicted = vcs::diff_summary(panel);
  check(conflicted.conflicted_paths.size() == 2 &&
            conflicted.conflicted_paths[0] == "src/alpha.cpp" &&
            conflicted.conflicted_paths[1] == "src/zeta.cpp",
        "conflicted paths sorted");
  const std::string blocked = vcs::commit_readiness(panel);
  check(contains(blocked, "VcsConflictsUnresolved") &&
            contains(blocked, "src/alpha.cpp,src/zeta.cpp"),
        "commit blocked by conflicts with paths");
  check(vcs::mark_resolved(&panel, "src/alpha.cpp").empty() &&
            panel.find_entry("src/alpha.cpp")->status ==
                vcs::FileStatus::Modified &&
            panel.find_entry("src/alpha.cpp")->staged &&
            panel.find_entry("src/alpha.cpp")->conflict ==
                vcs::ConflictKind::None,
        "resolve makes staged modification");
  check(vcs::mark_resolved(&panel, "src/zeta.cpp").empty() &&
            vcs::commit_readiness(panel).empty(),
        "all resolved, commit ready again");
  // Nothing staged / detached / clean tree.
  vcs::VcsPanel unstaged;
  (void)vcs::set_branch(&unstaged, "main", 0, 0);
  (void)vcs::add_entry(&unstaged,
                       entry("a.txt", vcs::FileStatus::Modified,
                             false, 1, 1));
  check(contains(vcs::commit_readiness(unstaged),
                 "VcsNothingStaged"),
        "nothing staged named");
  vcs::VcsPanel detached;
  (void)vcs::add_entry(&detached,
                       entry("a.txt", vcs::FileStatus::Modified,
                             true, 1, 1));
  check(contains(vcs::commit_readiness(detached),
                 "VcsDetachedHead"),
        "detached head named");
  vcs::VcsPanel clean;
  (void)vcs::set_branch(&clean, "main", 0, 0);
  (void)vcs::add_entry(&clean,
                       entry("a.txt",
                             vcs::FileStatus::Unmodified));
  (void)vcs::add_entry(&clean,
                       entry("b.log", vcs::FileStatus::Ignored));
  const vcs::DiffSummary clean_summary = vcs::diff_summary(clean);
  check(clean_summary.clean() && clean_summary.dirty == 0,
        "unmodified plus ignored is clean");
  check(contains(vcs::describe_panel(panel), "NOT_VERIFIED") &&
            contains(vcs::describe_panel(panel), "branch=main") &&
            contains(vcs::describe_panel(detached),
                     "branch=detached"),
        "vcs describe carries NOT_VERIFIED");
}

}  // namespace

int main() {
  test_profile_validation();
  test_bake_entry_validation();
  test_build_panel_transactions();
  test_build_manifest_and_plan();
  test_sample_validation();
  test_profiler_panel_transactions();
  test_profiler_import();
  test_profiler_stats_and_budgets();
  test_entry_validation();
  test_vcs_panel_transactions();
  test_vcs_summary_and_readiness();
  std::printf("editor61 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
