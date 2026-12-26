// Fifty-eighth cut: editor step 8 data layers --
// plugin system (manifest field validation, semantic
// version parse/precedence, permission enum with deny
// policy, dependency topological load order, named cycle
// refusal), multi-viewport layout (slot rects, split
// ratio validation, single focus, camera binding
// uniqueness), output log / console panel on the existing
// wf::LogLevel + diagnostics sensitive markers (level /
// category / search filtering, ring buffer cap with
// dropped count, text export, sensitive-key refusal).
// Own main, single TU, header-only. Real-window GUI /
// mouse / real GPU / dynamic plugin loading / live log
// streaming NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_editor58.cpp -o /tmp/t58editor
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "weftforge/editor/editor_console_log58.h"
#include "weftforge/editor/editor_multi_viewport58.h"
#include "weftforge/editor/editor_plugin58.h"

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

// ---- plugin system ----------------------------------------------
using namespace wf::editor::plugin58;

Manifest good_manifest(const std::string& id,
                       const std::string& version = "1.0.0") {
  Manifest m;
  m.id = id;
  m.name = "Plugin " + id;
  m.version = version;
  m.api_version = 2;
  m.entry = "plugins/" + id + "/main.lua";
  m.permissions = {Permission::EditorUi,
                   Permission::SceneRead};
  return m;
}

int cmp(const char* a, const char* b) {
  SemVer va, vb;
  if (!parse_semver(a, &va).empty() ||
      !parse_semver(b, &vb).empty())
    return 99;
  return compare_semver(va, vb);
}

void test_semver() {
  SemVer v;
  check(parse_semver("1.2.3", &v).empty() && v.major == 1 &&
            v.minor == 2 && v.patch == 3 &&
            v.prerelease.empty(),
        "semver plain parse");
  check(parse_semver("0.0.0", &v).empty(), "semver zeros");
  check(parse_semver("10.20.30-alpha.1+build.42", &v)
                .empty() &&
            v.prerelease.size() == 2 &&
            semver_to_string(v) == "10.20.30-alpha.1",
        "semver prerelease+build, build dropped");
  check(contains(parse_semver("", &v),
                 "PluginVersionInvalid"),
        "semver empty named");
  check(contains(parse_semver("1.2", &v),
                 "PluginVersionInvalid"),
        "semver two parts named");
  check(contains(parse_semver("1.2.3.4", &v),
                 "PluginVersionInvalid"),
        "semver four parts named");
  check(contains(parse_semver("01.2.3", &v),
                 "PluginVersionInvalid"),
        "semver leading zero named");
  check(contains(parse_semver("1.2.x", &v),
                 "PluginVersionInvalid"),
        "semver non-numeric named");
  check(contains(parse_semver("v1.2.3", &v),
                 "PluginVersionInvalid"),
        "semver v prefix named");
  check(contains(parse_semver("1.2.3-", &v),
                 "PluginVersionInvalid"),
        "semver empty prerelease named");
  check(contains(parse_semver("1.2.3-alpha..1", &v),
                 "PluginVersionInvalid"),
        "semver empty prerelease id named");
  check(contains(parse_semver("1.2.3-01", &v),
                 "PluginVersionInvalid"),
        "semver prerelease leading zero named");
  check(contains(parse_semver("1.2.3+", &v),
                 "PluginVersionInvalid"),
        "semver empty build named");
  check(contains(parse_semver("4294967296.0.0", &v),
                 "PluginVersionInvalid"),
        "semver overflow named");
  SemVer keep;
  keep.major = 7;
  (void)parse_semver("bogus", &keep);
  check(keep.major == 7, "semver refusal leaves out untouched");

  check(cmp("1.0.0", "1.0.0") == 0, "semver equal");
  check(cmp("1.0.0", "2.0.0") < 0 && cmp("2.0.0", "1.9.9") > 0,
        "semver major precedence");
  check(cmp("1.2.0", "1.10.0") < 0, "semver minor numeric");
  check(cmp("1.0.9", "1.0.10") < 0, "semver patch numeric");
  check(cmp("1.0.0-alpha", "1.0.0") < 0,
        "semver prerelease below release");
  check(cmp("1.0.0-alpha", "1.0.0-alpha.1") < 0,
        "semver shorter prerelease lower");
  check(cmp("1.0.0-alpha.1", "1.0.0-alpha.beta") < 0,
        "semver numeric id below alphanumeric");
  check(cmp("1.0.0-alpha.beta", "1.0.0-beta") < 0 &&
            cmp("1.0.0-beta", "1.0.0-beta.2") < 0 &&
            cmp("1.0.0-beta.2", "1.0.0-beta.11") < 0 &&
            cmp("1.0.0-beta.11", "1.0.0-rc.1") < 0 &&
            cmp("1.0.0-rc.1", "1.0.0") < 0,
        "semver.org precedence chain");
  check(cmp("1.0.0+build1", "1.0.0+build2") == 0,
        "semver build metadata ignored");
}

void test_manifest_validation() {
  check(validate_manifest(good_manifest("alpha")).empty(),
        "manifest good");
  Manifest m = good_manifest("Alpha");
  check(contains(validate_manifest(m), "PluginIdInvalid"),
        "manifest uppercase id named");
  m = good_manifest("1alpha");
  check(contains(validate_manifest(m), "PluginIdInvalid"),
        "manifest digit-first id named");
  m = good_manifest("");
  check(contains(validate_manifest(m), "PluginIdInvalid"),
        "manifest empty id named");
  m = good_manifest("a..b");
  check(contains(validate_manifest(m), "PluginIdInvalid"),
        "manifest double-dot id named");
  m = good_manifest("alpha");
  m.name = "   ";
  check(contains(validate_manifest(m), "PluginNameInvalid"),
        "manifest blank name named");
  m = good_manifest("alpha");
  m.version = "1.0";
  check(contains(validate_manifest(m), "PluginVersionInvalid"),
        "manifest bad version named");
  m = good_manifest("alpha");
  m.api_version = 0;
  check(contains(validate_manifest(m),
                 "PluginApiVersionUnsupported"),
        "manifest api 0 named");
  m.api_version = kMaxApiVersion + 1;
  check(contains(validate_manifest(m),
                 "PluginApiVersionUnsupported"),
        "manifest api too new named");
  m = good_manifest("alpha");
  m.entry = "../escape.lua";
  check(contains(validate_manifest(m), "PluginEntryInvalid"),
        "manifest entry traversal named");
  m.entry = "/abs/path.lua";
  check(contains(validate_manifest(m), "PluginEntryInvalid"),
        "manifest entry absolute named");
  m.entry = "C:\\plugins\\main.lua";
  check(contains(validate_manifest(m), "PluginEntryInvalid"),
        "manifest entry windows path named");
  m.entry = "";
  check(contains(validate_manifest(m), "PluginEntryInvalid"),
        "manifest entry empty named");
  m = good_manifest("alpha");
  m.description.assign(kMaxDescriptionLength + 1, 'x');
  check(contains(validate_manifest(m),
                 "PluginDescriptionTooLong"),
        "manifest description cap named");
  m = good_manifest("alpha");
  m.permissions.push_back(Permission::SceneRead);
  check(contains(validate_manifest(m),
                 "PluginPermissionDuplicate"),
        "manifest duplicate permission named");
  m = good_manifest("alpha");
  m.dependencies = {{"alpha", "1.0.0"}};
  check(contains(validate_manifest(m), "PluginDependencySelf"),
        "manifest self dependency named");
  m.dependencies = {{"beta", "1.0.0"}, {"beta", "2.0.0"}};
  check(contains(validate_manifest(m),
                 "PluginDependencyDuplicate"),
        "manifest duplicate dependency named");
  m.dependencies = {{"Bad Id", "1.0.0"}};
  check(contains(validate_manifest(m),
                 "PluginDependencyIdInvalid"),
        "manifest bad dependency id named");
  m.dependencies = {{"beta", "soon"}};
  check(contains(validate_manifest(m),
                 "PluginDependencyVersionInvalid"),
        "manifest bad dependency version named");
  check(std::string(permission_name(Permission::ProcessExec)) ==
            "process_exec",
        "permission name stable");
}

void test_plugin_catalog() {
  check(!kRealWindowVerified && !kDynamicLoadVerified &&
            !kSandboxVerified,
        "plugin58 not verified flags");
  PluginCatalog catalog;
  check(catalog.add(good_manifest("core")).empty(),
        "catalog add core");
  Manifest ui = good_manifest("ui_ext");
  ui.dependencies = {{"core", "1.0.0"}};
  check(catalog.add(ui).empty(), "catalog add dependent");
  Manifest tools = good_manifest("tools", "2.1.0");
  tools.dependencies = {{"ui_ext", "1.0.0"}, {"core", "0.9.0"}};
  check(catalog.add(tools).empty(), "catalog add tools");
  check(catalog.size() == 3 && catalog.find("core") != nullptr &&
            catalog.find("nope") == nullptr,
        "catalog size/find");
  check(contains(catalog.add(good_manifest("core")),
                 "PluginIdDuplicate"),
        "catalog duplicate id named");
  check(catalog.size() == 3, "catalog refusal untouched");

  // Permission deny policy (defaults).
  Manifest evil = good_manifest("evil");
  evil.permissions = {Permission::ProcessExec};
  const std::string denied = catalog.add(evil);
  check(contains(denied, "PluginPermissionDenied") &&
            contains(denied, "process_exec"),
        "catalog process_exec denied by name");
  evil.permissions = {Permission::FilesystemWrite};
  check(contains(catalog.add(evil), "PluginPermissionDenied"),
        "catalog filesystem_write denied");
  evil.permissions = {Permission::Network,
                      Permission::ProjectWrite};
  check(catalog.add(evil).empty(),
        "catalog allowed permissions pass");
  check(catalog.remove("evil") && !catalog.remove("evil"),
        "catalog remove");

  // A permissive host policy lifts the denial.
  PermissionPolicy open;
  open.denied.clear();
  PluginCatalog open_catalog(open);
  evil.permissions = {Permission::ProcessExec};
  check(open_catalog.add(evil).empty(),
        "catalog open policy allows process_exec");

  // Load order: dependencies first, deterministic.
  const LoadOrderResult order = catalog.resolve_load_order();
  check(order.ok() && order.order.size() == 3 &&
            order.order[0] == "core" &&
            order.order[1] == "ui_ext" &&
            order.order[2] == "tools",
        "load order topological");
  PluginCatalog flat;
  (void)flat.add(good_manifest("zeta"));
  (void)flat.add(good_manifest("beta"));
  (void)flat.add(good_manifest("mid"));
  const LoadOrderResult flat_order = flat.resolve_load_order();
  check(flat_order.ok() && flat_order.order[0] == "beta" &&
            flat_order.order[1] == "mid" &&
            flat_order.order[2] == "zeta",
        "load order lexicographic tie-break");
  PluginCatalog empty;
  check(empty.resolve_load_order().ok() &&
            empty.resolve_load_order().order.empty(),
        "load order empty catalog");

  // Missing dependency.
  PluginCatalog missing;
  Manifest needy = good_manifest("needy");
  needy.dependencies = {{"ghost", "1.0.0"}};
  (void)missing.add(needy);
  const LoadOrderResult miss = missing.resolve_load_order();
  check(contains(miss.error, "PluginDependencyMissing") &&
            contains(miss.error, "ghost") && miss.order.empty(),
        "missing dependency named, no order");

  // Dependency below minimum version (prerelease counts).
  PluginCatalog old;
  (void)old.add(good_manifest("core", "1.0.0-rc.1"));
  Manifest wants = good_manifest("wants");
  wants.dependencies = {{"core", "1.0.0"}};
  (void)old.add(wants);
  const LoadOrderResult too_old = old.resolve_load_order();
  check(contains(too_old.error,
                 "PluginDependencyVersionTooOld") &&
            contains(too_old.error, "have=1.0.0-rc.1"),
        "too-old dependency named with versions");

  // Cycle: a -> b -> c -> a, spelled out.
  PluginCatalog cyclic;
  Manifest a = good_manifest("aaa");
  a.dependencies = {{"bbb", "1.0.0"}};
  Manifest b = good_manifest("bbb");
  b.dependencies = {{"ccc", "1.0.0"}};
  Manifest c = good_manifest("ccc");
  c.dependencies = {{"aaa", "1.0.0"}};
  (void)cyclic.add(a);
  (void)cyclic.add(b);
  (void)cyclic.add(c);
  const LoadOrderResult cycle = cyclic.resolve_load_order();
  check(contains(cycle.error, "PluginDependencyCycle") &&
            contains(cycle.error, "aaa->bbb->ccc->aaa") &&
            cycle.order.empty(),
        "cycle named with path");
  // A plugin hanging off the cycle does not hide it.
  Manifest tail = good_manifest("tail");
  tail.dependencies = {{"aaa", "1.0.0"}};
  (void)cyclic.add(tail);
  check(contains(cyclic.resolve_load_order().error,
                 "PluginDependencyCycle"),
        "cycle with dependent tail still named");
  check(contains(describe_catalog(catalog), "NOT_VERIFIED"),
        "plugin describe carries NOT_VERIFIED");
}

// ---- multi-viewport ----------------------------------------------
using namespace wf::editor::viewport58;

void test_viewport() {
  check(!wf::editor::viewport58::kRealWindowVerified &&
            !kRealMouseVerified && !kRealGpuVerified,
        "viewport58 not verified flags");
  check(layout_slot_count(LayoutKind::Quad) == 4 &&
            layout_slot_count(LayoutKind::TripleLeft) == 3,
        "layout slot counts");
  check(validate_split_ratios({0.5, 0.5}).empty() &&
            validate_split_ratios({1.0}).empty() &&
            validate_split_ratios({0.25, 0.25, 0.5}).empty(),
        "split ratios valid");
  check(contains(validate_split_ratios({}),
                 "ViewportSplitRatioCountInvalid"),
        "split ratios empty named");
  check(contains(validate_split_ratios({0.5, 0.4}),
                 "ViewportSplitRatioSumInvalid"),
        "split ratios sum named");
  check(contains(validate_split_ratios({0.05, 0.95}),
                 "ViewportSplitRatioOutOfRange"),
        "split ratio too small named");
  check(contains(validate_split_ratios(
                     {std::numeric_limits<double>::quiet_NaN(),
                      0.5}),
                 "ViewportSplitRatioNotFinite"),
        "split ratio NaN named");

  MultiViewportLayout layout;
  check(layout.slot_count() == 0 && layout.focused_id().empty(),
        "layout starts empty");
  check(layout.build(LayoutKind::Single).empty() &&
            layout.slot_count() == 1 &&
            layout.focused_id() == "vp0" &&
            near(layout.covered_fraction(), 1.0),
        "single layout");
  check(layout.build(LayoutKind::SplitVertical, 0.6).empty() &&
            layout.slot_count() == 2 &&
            near(layout.find("vp0")->rect.w, 0.6) &&
            near(layout.find("vp1")->rect.x, 0.6) &&
            near(layout.covered_fraction(), 1.0),
        "split vertical geometry");
  check(layout.build(LayoutKind::SplitHorizontal, 0.25)
                .empty() &&
            near(layout.find("vp1")->rect.y, 0.25) &&
            near(layout.find("vp1")->rect.h, 0.75),
        "split horizontal geometry");
  check(layout.build(LayoutKind::Quad).empty() &&
            layout.slot_count() == 4 &&
            near(layout.covered_fraction(), 1.0),
        "quad layout covers area");
  check(layout.build(LayoutKind::TripleLeft, 0.5).empty() &&
            layout.slot_count() == 3 &&
            near(layout.covered_fraction(), 1.0),
        "triple layout covers area");
  const std::uint64_t rev = layout.revision();
  check(contains(layout.build(LayoutKind::Quad, 0.05),
                 "ViewportSplitRatioOutOfRange") &&
            layout.slot_count() == 3 &&
            layout.revision() == rev,
        "bad ratio build refused, layout untouched");

  // Focus: exactly one, settable, cyclable.
  check(layout.build(LayoutKind::Quad).empty(), "quad rebuild");
  check(layout.set_focus("vp2").empty() &&
            layout.focused_id() == "vp2",
        "set focus");
  check(contains(layout.set_focus("vp9"),
                 "ViewportSlotUnknown") &&
            layout.focused_id() == "vp2",
        "focus unknown named, focus kept");
  check(layout.focus_next() == "vp3" &&
            layout.focus_next() == "vp0",
        "focus next wraps");

  // Camera binding uniqueness.
  check(layout.bind_camera("vp0", "cam_main").empty() &&
            layout.slot_for_camera("cam_main") == "vp0",
        "bind camera");
  check(layout.bind_camera("vp0", "cam_main").empty(),
        "rebind same slot no-op ok");
  const std::string dup = layout.bind_camera("vp1", "cam_main");
  check(contains(dup, "ViewportCameraAlreadyBound") &&
            contains(dup, "slot=vp0") &&
            layout.find("vp1")->camera_id.empty(),
        "camera duplicate binding named");
  check(contains(layout.bind_camera("vp9", "cam_x"),
                 "ViewportSlotUnknown"),
        "bind unknown slot named");
  check(layout.unbind_camera("vp0").empty() &&
            layout.bind_camera("vp1", "cam_main").empty() &&
            layout.slot_for_camera("cam_main") == "vp1",
        "unbind then rebind elsewhere");
  check(layout.slot_for_camera("").empty() &&
            layout.slot_for_camera("cam_ghost").empty(),
        "slot_for_camera empty/unknown");

  // View mode + rect edits.
  check(layout.set_view_mode("vp1", ViewMode::Top).empty() &&
            layout.find("vp1")->mode == ViewMode::Top,
        "set view mode");
  check(contains(layout.set_view_mode("vp9", ViewMode::Top),
                 "ViewportSlotUnknown"),
        "view mode unknown named");
  check(contains(layout.set_rect("vp0", {0.0, 0.0, 0.05, 0.5}),
                 "ViewportRectTooSmall"),
        "rect too small named");
  check(contains(layout.set_rect("vp0", {-0.1, 0.0, 0.5, 0.5}),
                 "ViewportRectOutOfBounds"),
        "rect out of bounds named");
  check(contains(layout.set_rect("vp0", {0.4, 0.0, 0.5, 0.5}),
                 "ViewportSlotOverlap"),
        "rect overlap named");
  check(layout.set_rect("vp0", {0.0, 0.0, 0.4, 0.5}).empty(),
        "rect shrink ok");

  // Custom install validation.
  MultiViewportLayout custom;
  check(contains(custom.install(LayoutKind::Single, {}),
                 "ViewportSlotCountInvalid"),
        "install empty named");
  ViewportSlot s1;
  s1.id = "main";
  s1.rect = {0.0, 0.0, 0.7, 1.0};
  s1.camera_id = "cam_a";
  ViewportSlot s2;
  s2.id = "main";
  s2.rect = {0.7, 0.0, 0.3, 1.0};
  check(contains(custom.install(LayoutKind::SplitVertical,
                                {s1, s2}),
                 "ViewportSlotIdDuplicate"),
        "install duplicate id named");
  s2.id = "side";
  s2.camera_id = "cam_a";
  check(contains(custom.install(LayoutKind::SplitVertical,
                                {s1, s2}),
                 "ViewportCameraDuplicate"),
        "install duplicate camera named");
  s2.camera_id = "";
  s2.rect = {0.6, 0.0, 0.4, 1.0};
  check(contains(custom.install(LayoutKind::SplitVertical,
                                {s1, s2}),
                 "ViewportSlotOverlap"),
        "install overlap named");
  s2.rect = {0.7, 0.0, 0.3, 1.0};
  check(custom.install(LayoutKind::SplitVertical, {s1, s2})
                .empty() &&
            custom.focused_id() == "main",
        "install custom ok, focus first");

  // Removal: focus reassignment + last-slot refusal.
  check(custom.set_focus("side").empty() &&
            custom.remove_slot("side").empty() &&
            custom.focused_id() == "main" &&
            custom.slot_count() == 1,
        "remove focused slot refocuses");
  check(contains(custom.remove_slot("main"),
                 "ViewportLastSlotRemovalRefused"),
        "last slot removal named");
  check(contains(custom.remove_slot("ghost"),
                 "ViewportSlotUnknown"),
        "remove unknown named");
  check(contains(describe_layout(layout), "NOT_VERIFIED"),
        "viewport describe carries NOT_VERIFIED");
}

// ---- console log ---------------------------------------------------
using namespace wf::editor::console58;
using wf::LogLevel;

void test_console() {
  check(!wf::editor::console58::kRealWindowVerified &&
            !kLiveStreamingVerified,
        "console58 not verified flags");
  check(std::string(level_name(LogLevel::Warn)) == "WARN" &&
            std::string(level_name(LogLevel::Fatal)) == "FATAL",
        "level names");
  check(sensitive_marker_in("all clean here").empty() &&
            sensitive_marker_in("the API_KEY is x") ==
                "api_key" &&
            sensitive_marker_in("Authorization: y") ==
                "authorization",
        "sensitive marker scan case-insensitive");

  ConsoleLog log(4 < kMinCapacity ? kMinCapacity : 4);
  check(log.capacity() == kMinCapacity,
        "capacity clamped to minimum");
  check(contains(log.set_capacity(2),
                 "ConsoleLogCapacityInvalid") &&
            contains(log.set_capacity(kMaxCapacity + 1),
                 "ConsoleLogCapacityInvalid"),
        "capacity out of range named");
  check(log.set_capacity(16).empty() && log.capacity() == 16,
        "capacity set");

  const PushResult p1 =
      log.push(LogLevel::Info, "editor", "opened scene", 100);
  check(p1.ok() && p1.sequence == 1 && log.size() == 1,
        "push first entry");
  check(log.push(LogLevel::Warn, "render", "slow frame", 110)
            .ok(),
        "push warn");
  check(log.push(LogLevel::Error, "render", "shader failed",
                 120)
            .ok(),
        "push error");
  check(log.push(LogLevel::Debug, "editor", "selection changed",
                 130)
            .ok(),
        "push debug");

  // Refusals store nothing and consume no sequence.
  check(contains(log.push(LogLevel::Info, "", "msg").error,
                 "ConsoleLogCategoryInvalid"),
        "empty category named");
  check(contains(log.push(LogLevel::Info, "editor", "").error,
                 "ConsoleLogMessageInvalid"),
        "empty message named");
  check(contains(
            log.push(LogLevel::Info, "editor", "two\nlines")
                .error,
            "ConsoleLogNewlineRefused"),
        "newline message named");
  const PushResult secret = log.push(
      LogLevel::Info, "net", "using password=hunter2 now");
  check(contains(secret.error,
                 "ConsoleLogSensitiveKeyRejected") &&
            contains(secret.error, "marker=password") &&
            !contains(secret.error, "hunter2"),
        "sensitive message refused, value not echoed");
  check(contains(log.push(LogLevel::Info, "auth_token", "hi")
                     .error,
                 "ConsoleLogSensitiveKeyRejected"),
        "sensitive category refused");
  check(log.size() == 4 && log.rejected_count() == 2,
        "refusals stored nothing, counted");
  check(log.push(LogLevel::Info, "editor", "saved", 140)
                .sequence == 5,
        "sequence not consumed by refusals");

  // Filtering: level, category, search.
  ConsoleFilter all;
  check(log.query(all).size() == 5, "filter all");
  ConsoleFilter warn_up;
  warn_up.min_level = LogLevel::Warn;
  const std::vector<LogEntry> warns = log.query(warn_up);
  check(warns.size() == 2 &&
            warns[0].level == LogLevel::Warn &&
            warns[1].level == LogLevel::Error,
        "filter min level");
  ConsoleFilter by_cat;
  by_cat.category = "render";
  check(log.query(by_cat).size() == 2, "filter category");
  ConsoleFilter search;
  search.search = "SCENE";
  check(log.query(search).size() == 1 &&
            log.query(search)[0].message == "opened scene",
        "search case-insensitive");
  search.search = "render";
  check(log.query(search).size() == 2,
        "search covers category text");
  search.search = "no such text";
  check(log.query(search).empty(), "search no match");
  ConsoleFilter combo;
  combo.min_level = LogLevel::Error;
  combo.category = "editor";
  check(log.query(combo).empty(), "filter combination");
  check(log.count_at_or_above(LogLevel::Warn) == 2 &&
            log.count_at_or_above(LogLevel::Trace) == 5,
        "count at or above");
  const std::vector<std::string> cats = log.categories();
  check(cats.size() == 2 && cats[0] == "editor" &&
            cats[1] == "render",
        "categories first-seen order");

  // Export text.
  const std::string text = log.export_text(warn_up);
  check(contains(text, "# Shuttleforge console export") &&
            contains(text, "entries=2") &&
            contains(text, "min_level=WARN") &&
            contains(text, "rejected=2"),
        "export header");
  check(contains(text, "[WARN] [render] slow frame") &&
            contains(text, "[ERROR] [render] shader failed") &&
            !contains(text, "opened scene") &&
            !contains(text, "hunter2"),
        "export rows filtered, no secret leak");

  // Ring buffer cap: oldest dropped, counted.
  ConsoleLog ring(kMinCapacity);
  for (int i = 0; i < 20; ++i)
    (void)ring.push(LogLevel::Info, "spam",
                    "line " + std::to_string(i));
  check(ring.size() == kMinCapacity &&
            ring.dropped_count() == 4 &&
            ring.entries().front().message == "line 4" &&
            ring.entries().back().message == "line 19" &&
            ring.entries().front().sequence == 5,
        "ring drops oldest, counts dropped");
  check(contains(ring.export_text(ConsoleFilter{}),
                 "dropped=4"),
        "export reports dropped");
  // Shrinking capacity trims newest-kept.
  ConsoleLog shrink(32);
  for (int i = 0; i < 24; ++i)
    (void)shrink.push(LogLevel::Info, "c",
                      "m" + std::to_string(i));
  check(shrink.set_capacity(16).empty() &&
            shrink.size() == 16 &&
            shrink.dropped_count() == 8 &&
            shrink.entries().front().message == "m8",
        "shrink keeps newest");
  shrink.clear();
  check(shrink.size() == 0 &&
            shrink.push(LogLevel::Info, "c", "after clear")
                    .sequence == 25,
        "clear keeps sequence monotonic");
  check(contains(describe_log(log), "NOT_VERIFIED"),
        "console describe carries NOT_VERIFIED");
}

}  // namespace

int main() {
  test_semver();
  test_manifest_validation();
  test_plugin_catalog();
  test_viewport();
  test_console();
  std::printf("editor58 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
