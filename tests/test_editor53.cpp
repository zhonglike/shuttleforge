// Fifty-third cut: editor step 3 data layers -- ini
// layout persistence (version check, corrupt-line named
// refusals), CJK system-font probe/coverage (no
// distribution, missing named), viewport scene frame
// descriptors (software Vulkan labelled, real GPU
// NOT_VERIFIED, frame sequence), Details field-level
// extractor (reflection table, type/range validation,
// read-only marks). Own main, single TU, header-only.
// Real-window GUI / real GPU NOT_VERIFIED headless.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_editor53.cpp -o /tmp/t53editor
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/editor/editor_cjk_font53.h"
#include "weftforge/editor/editor_details_extract53.h"
#include "weftforge/editor/editor_layout_persist53.h"
#include "weftforge/editor/editor_viewport_scene53.h"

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
std::string replace_once(std::string s, const std::string& from,
                         const std::string& to) {
  const std::size_t at = s.find(from);
  if (at != std::string::npos) s.replace(at, from.size(), to);
  return s;
}

using namespace wf::editor;

void test_layout_ini() {
  shell::DockLayout layout = shell::shuttleforge_current_layout();
  layout.params.left_ratio = 0.22f;
  layout.set_visible(shell::PanelId::History, true);
  layout.move_panel(shell::PanelId::History,
                    shell::DockZone::Right);
  const std::string ini = layout53::serialize_layout_ini(layout);
  check(contains(ini, "[Layout]"), "ini layout section");
  check(contains(ini, "version=1"), "ini version");
  check(contains(ini, "[Panel.Viewport]"), "ini viewport panel");
  std::string err;
  const auto parsed = layout53::parse_layout_ini(ini, &err);
  check(parsed.has_value(), "ini roundtrip parses");
  if (parsed) {
    check(std::abs(parsed->params.left_ratio - 0.22f) < 1e-3f,
          "ini params roundtrip");
    const shell::PanelDesc* hist =
        parsed->find(shell::PanelId::History);
    check(hist != nullptr && hist->visible &&
              hist->zone == shell::DockZone::Right,
          "ini panel zone/visible roundtrip");
    check(parsed->panels.size() == layout.panels.size(),
          "ini panel count roundtrip");
    const shell::LayoutResult solved =
        shell::solve_layout(*parsed, 1920, 1080);
    check(solved.ok(), "ini layout solves");
  }
  // Version mismatch: named refusal, no partial layout.
  err.clear();
  check(!layout53::parse_layout_ini(
             replace_once(ini, "version=1", "version=2"), &err)
             .has_value(),
        "ini version mismatch refused");
  check(contains(err, "LayoutIniVersionMismatch") &&
            contains(err, "found=2"),
        "ini version mismatch named");
  // Missing version.
  err.clear();
  check(!layout53::parse_layout_ini(
             replace_once(ini, "version=1\n", ""), &err)
             .has_value() &&
            contains(err, "LayoutIniMissingVersion"),
        "ini missing version named");
  // Corrupt line (no '=').
  err.clear();
  check(!layout53::parse_layout_ini(
             replace_once(ini, "left_ratio=0.220", "left_ratio"),
             &err)
             .has_value() &&
            contains(err, "LayoutIniCorruptLine"),
        "ini corrupt line named");
  // Bad number / out-of-range ratio.
  err.clear();
  check(!layout53::parse_layout_ini(
             replace_once(ini, "left_ratio=0.220",
                          "left_ratio=abc"),
             &err)
             .has_value() &&
            contains(err, "LayoutIniCorruptLine"),
        "ini bad number named");
  err.clear();
  check(!layout53::parse_layout_ini(
             replace_once(ini, "left_ratio=0.220",
                          "left_ratio=1.500"),
             &err)
             .has_value() &&
            contains(err, "value_out_of_range"),
        "ini ratio range named");
  // Unknown panel / zone / key, duplicate, missing panel.
  err.clear();
  check(!layout53::parse_layout_ini(
             replace_once(ini, "[Panel.History]",
                          "[Panel.Nope]"),
             &err)
             .has_value() &&
            contains(err, "LayoutIniUnknownPanel"),
        "ini unknown panel named");
  err.clear();
  check(!layout53::parse_layout_ini(
             replace_once(ini, "zone=Center", "zone=Middle"),
             &err)
             .has_value() &&
            contains(err, "LayoutIniUnknownZone"),
        "ini unknown zone named");
  err.clear();
  check(!layout53::parse_layout_ini(
             ini + "[Layout]\nversion=1\n", &err)
             .has_value() &&
            contains(err, "duplicate_section"),
        "ini duplicate section named");
  err.clear();
  const std::string no_status = ini.substr(
      0, ini.find("[Panel.StatusBar]"));
  check(!layout53::parse_layout_ini(no_status, &err)
             .has_value() &&
            contains(err, "LayoutIniMissingPanel"),
        "ini missing panel named");
  check(!layout53::parse_layout_ini("", &err).has_value(),
        "ini empty refused");
  // Enable policy.
  layout53::LayoutPersistConfig cfg;
  check(cfg.enabled, "persist enabled by default");
  check(layout53::validate_persist_config(cfg).empty(),
        "persist config valid");
  const auto name = layout53::ini_filename_for_imgui(cfg);
  check(name.has_value() &&
            *name == "shuttleforge_editor_layout.ini",
        "persist filename for imgui");
  cfg.enabled = false;
  const auto off = layout53::ini_filename_for_imgui(cfg);
  check(off.has_value() && off->empty(),
        "persist disabled gives empty filename");
  cfg.enabled = true;
  cfg.filename = "../escape.ini";
  check(contains(layout53::validate_persist_config(cfg),
                 "LayoutIniFilenameNotPlain"),
        "persist path escape named");
  cfg.filename = "layout.txt";
  check(contains(layout53::validate_persist_config(cfg),
                 "LayoutIniFilenameNotIni"),
        "persist non-ini named");
  cfg.filename = layout53::kLayoutIniDefaultFilename;
  cfg.version = 99;
  check(contains(layout53::validate_persist_config(cfg),
                 "LayoutIniVersionMismatch"),
        "persist config version named");
}

void test_cjk_font() {
  check(!cjk53::kCjkFontBundled &&
            !cjk53::kCjkFontRedistributed &&
            !cjk53::kCjkFontCopiedIntoProject,
        "cjk no distribution policy");
  const auto linux =
      cjk53::system_cjk_candidates(cjk53::FontPlatform::Linux);
  check(linux.size() >= 3, "cjk linux candidates");
  check(cjk53::system_cjk_candidates(cjk53::FontPlatform::Windows)
                .size() >= 2,
        "cjk windows candidates");
  check(cjk53::system_cjk_candidates(cjk53::FontPlatform::MacOS)
                .size() >= 2,
        "cjk macos candidates");
  // Injected probe: second candidate present.
  auto probe = [&linux](const std::string& path) {
    cjk53::FontProbeResult r;
    r.path = path;
    if (path == linux[1].path) {
      r.exists = true;
      r.is_regular_file = true;
      r.size_bytes = 123456;
    }
    return r;
  };
  const auto sel =
      cjk53::select_system_cjk_font(cjk53::FontPlatform::Linux,
                                    probe);
  check(sel.ok(), "cjk selection ok");
  check(sel.selected.path == linux[1].path, "cjk first usable");
  check(sel.tried == 2, "cjk tried count");
  check(!sel.redistributed, "cjk selection not redistributed");
  // None present: named missing.
  auto probe_none = [](const std::string& path) {
    cjk53::FontProbeResult r;
    r.path = path;
    return r;
  };
  const auto missing = cjk53::select_system_cjk_font(
      cjk53::FontPlatform::Windows, probe_none);
  check(!missing.ok() &&
            contains(missing.error, "CjkFontMissing") &&
            contains(missing.error, "platform=windows"),
        "cjk missing named");
  // Zero-byte file is not usable.
  auto probe_zero = [](const std::string& path) {
    cjk53::FontProbeResult r;
    r.path = path;
    r.exists = true;
    r.is_regular_file = true;
    r.size_bytes = 0;
    return r;
  };
  check(!cjk53::select_system_cjk_font(
             cjk53::FontPlatform::MacOS, probe_zero)
             .ok(),
        "cjk zero-byte unusable");
  // Real read-only probe on a nonexistent path.
  const auto real =
      cjk53::probe_font_path_readonly("/nonexistent/font.ttc");
  check(!real.usable(), "cjk real probe missing path");
  // Coverage.
  const std::vector<cjk53::GlyphRange> full =
      cjk53::required_glyph_ranges();
  check(cjk53::check_glyph_coverage(full).ok(),
        "cjk full coverage ok");
  std::vector<cjk53::GlyphRange> partial = {
      {0x0020, 0x00FF, "latin_basic"},
      {0x4E00, 0x9FFF, "cjk_unified"},
  };
  const auto cov = cjk53::check_glyph_coverage(partial);
  check(!cov.ok() &&
            contains(cov.error, "CjkGlyphCoverageMissing") &&
            contains(cov.error, "hiragana"),
        "cjk partial coverage named");
  // Split ranges union-cover.
  std::vector<cjk53::GlyphRange> split = full;
  split.push_back({0x4E00, 0x6000, "part"});
  check(cjk53::range_covered({0x4E00, 0x9FFF, "x"},
                             {{0x4E00, 0x6000, "a"},
                              {0x6001, 0x9FFF, "b"}}),
        "cjk union coverage");
  check(!cjk53::range_covered({0x4E00, 0x9FFF, "x"},
                              {{0x4E00, 0x6000, "a"},
                               {0x6002, 0x9FFF, "b"}}),
        "cjk gap not covered");
  check(cjk53::codepoint_covered(0x4E2D, full),
        "cjk codepoint covered");
  check(!cjk53::codepoint_covered(0x1F600, full),
        "emoji not in required coverage");
  // UTF-8 strict decode + missing codepoints.
  std::string err;
  const auto cps = cjk53::decode_utf8_strict("A\xe4\xb8\xad", &err);
  check(cps.has_value() && cps->size() == 2 &&
            (*cps)[1] == 0x4E2D,
        "utf8 decode cjk");
  check(!cjk53::decode_utf8_strict("\xff\xfe", &err)
             .has_value() &&
            contains(err, "Utf8Invalid"),
        "utf8 invalid named");
  check(!cjk53::decode_utf8_strict("\xc0\x80", &err)
             .has_value(),
        "utf8 overlong refused");
  const auto miss =
      cjk53::missing_codepoints("A\xe4\xb8\xad", partial, &err);
  check(miss.has_value() && miss->empty(),
        "missing codepoints none when covered");
  const auto miss2 = cjk53::missing_codepoints(
      "\xe3\x81\x82", partial, &err);  // hiragana a
  check(miss2.has_value() && miss2->size() == 1 &&
            (*miss2)[0] == 0x3042,
        "missing codepoints hiragana");
  // Merge plan validation.
  cjk53::FontMergePlan plan;
  plan.cjk_font_path = linux[0].path;
  plan.glyph_ranges = full;
  check(cjk53::validate_font_merge_plan(plan, full).empty(),
        "merge plan ok");
  plan.redistribute = true;
  check(contains(cjk53::validate_font_merge_plan(plan, full),
                 "CjkFontRedistributionRefused"),
        "merge plan redistribution refused");
  plan.redistribute = false;
  check(contains(cjk53::validate_font_merge_plan(plan, partial),
                 "CjkGlyphCoverageMissing"),
        "merge plan coverage gate");
}

void test_viewport_scene() {
  check(!viewport53::kRealGpuVerified,
        "viewport real gpu not verified");
  viewport53::ViewportSceneWiring wiring;
  wiring.scene_name = "main";
  wiring.scene_object_count = 42;
  wiring.has_camera = true;
  wiring.has_light = true;
  wiring.viewport_rect = {300, 60, 1280, 720};
  wiring.dpi = 1.0f;
  check(viewport53::validate_wiring(wiring).empty(),
        "wiring ok");
  viewport53::ViewportSceneWiring no_cam = wiring;
  no_cam.has_camera = false;
  check(contains(viewport53::validate_wiring(no_cam),
                 "ViewportWiringNoCamera"),
        "wiring no camera named");
  viewport53::FrameSequenceValidator seq;
  auto frame = [&](std::uint64_t i) {
    return viewport53::make_frame_desc(
        wiring, i,
        "viewport/frame_" + std::to_string(i) + ".png");
  };
  const auto f0 = frame(0);
  check(f0.width == 1280 && f0.height == 720,
        "frame size from rect");
  check(viewport53::validate_frame_desc(f0).empty(),
        "frame desc ok");
  check(contains(viewport53::describe_frame(f0),
                 "software_vulkan_llvmpipe"),
        "frame labelled software vulkan");
  check(seq.accept(f0).empty(), "seq first frame");
  check(seq.accept(frame(1)).empty(), "seq second frame");
  check(contains(seq.accept(frame(1)),
                 "ViewportFrameDuplicate"),
        "seq duplicate named");
  check(contains(seq.accept(frame(0)),
                 "ViewportFrameRegression"),
        "seq regression named");
  check(contains(seq.accept(frame(5)), "ViewportFrameGap"),
        "seq gap named");
  check(seq.accepted_count() == 2,
        "seq rejects do not advance");
  check(seq.accept(frame(2)).empty(), "seq resync next");
  seq.reset();
  check(seq.accept(frame(100)).empty(),
        "seq reset new base");
  // Descriptor refusals.
  auto bad = frame(101);
  bad.real_gpu_claimed = true;
  check(contains(viewport53::validate_frame_desc(bad),
                 "ViewportRealGpuNotVerified"),
        "real gpu claim refused");
  bad = frame(101);
  bad.backend = viewport53::ViewportBackend::RealGpu;
  check(contains(viewport53::validate_frame_desc(bad),
                 "ViewportRealGpuNotVerified"),
        "real gpu backend refused");
  bad = frame(101);
  bad.width = 0;
  check(contains(viewport53::validate_frame_desc(bad),
                 "ViewportBadDimensions"),
        "bad dimensions named");
  bad = frame(101);
  bad.texture_path = "../escape.png";
  check(contains(viewport53::validate_frame_desc(bad),
                 "ViewportTexturePathNotRelative"),
        "texture escape named");
  bad = frame(101);
  bad.texture_path = "/abs/frame.png";
  check(contains(viewport53::validate_frame_desc(bad),
                 "ViewportTexturePathNotRelative"),
        "texture absolute named");
  bad = frame(101);
  bad.texture_path = "viewport/frame.bmp";
  check(contains(viewport53::validate_frame_desc(bad),
                 "ViewportTexturePathBadExtension"),
        "texture extension named");
  bad = frame(101);
  bad.has_camera = false;
  check(contains(viewport53::validate_frame_desc(bad),
                 "ViewportNoCamera"),
        "frame no camera named");
  check(viewport53::frame_desc_hash(frame(7)) ==
            viewport53::frame_desc_hash(frame(7)),
        "frame hash deterministic");
  check(viewport53::frame_desc_hash(frame(7)) !=
            viewport53::frame_desc_hash(frame(8)),
        "frame hash differs per frame");
}

void test_details_extract() {
  const details53::FieldRegistry reg =
      details53::builtin_field_registry();
  check(reg.size() == 17, "registry field count");
  check(reg.find("Camera", "FovYDegrees") != nullptr,
        "registry camera fov");
  check(reg.find("Camera", "Nope") == nullptr,
        "registry unknown field null");
  details53::FieldRegistry dup = reg;
  check(contains(dup.add(details53::plain(
                     "Actor", "Name",
                     shell::PropertyType::String)),
                 "DetailsFieldDuplicate"),
        "registry duplicate named");

  SceneObject obj;
  obj.id = ObjectId{0xabc, 7};
  obj.name = "Hero";
  obj.transform.position = {1.0f, 2.0f, 3.0f};
  obj.components.mesh = MeshComponent{AssetId{0x11, 0x22}};
  MaterialComponent mat;
  mat.metallic = 0.5f;
  mat.roughness = 0.25f;
  obj.components.material = mat;
  CameraComponent cam;
  cam.fov_y_degrees = 60.0f;
  cam.near_plane = 0.1f;
  cam.far_plane = 500.0f;
  obj.components.camera = cam;

  const auto all = details53::extract_details(obj);
  check(all.ok(), "extract ok");
  // Actor5 + Transform3 + Mesh1 + Material5 + Camera3.
  check(all.rows.size() == 17, "extract row count");
  auto find_row = [&](const char* cat, const char* name) {
    for (const auto& r : all.rows)
      if (r.category == cat && r.name == name) return &r;
    return static_cast<const shell::PropertyRow*>(nullptr);
  };
  const auto* kind = find_row("Actor", "Kind");
  check(kind != nullptr && kind->value == "Camera" &&
            !kind->editable,
        "kind read-only");
  const auto* id = find_row("Actor", "Id");
  check(id != nullptr && id->value.size() == 32 &&
            !id->editable,
        "id hex read-only");
  const auto* loc = find_row("Transform", "Location");
  check(loc != nullptr && loc->value == "1,2,3" &&
            loc->editable,
        "location field-level");
  const auto* met = find_row("Material", "Metallic");
  check(met != nullptr && met->value == "0.5" && met->editable,
        "metallic field-level");
  const auto* mesh_asset = find_row("Mesh", "Asset");
  check(mesh_asset != nullptr && !mesh_asset->editable,
        "mesh asset read-only");
  check(details53::validate_extracted_rows(all.rows).empty(),
        "extracted rows cross-field ok");

  const auto cam_rows = details53::extract_component(obj, "Camera");
  check(cam_rows.ok() && cam_rows.rows.size() == 3,
        "extract component camera");
  SceneObject bare;
  bare.name = "Bare";
  const auto absent =
      details53::extract_component(bare, "Camera");
  check(!absent.ok() &&
            contains(absent.error, "DetailsComponentAbsent"),
        "absent component named");
  const auto unknown =
      details53::extract_component(obj, "Physics");
  check(!unknown.ok() &&
            contains(unknown.error, "DetailsUnknownComponent"),
        "unknown component named");
  check(details53::extract_details(bare).rows.size() == 8,
        "bare object actor+transform only");

  // Locked object extracts read-only.
  obj.locked = true;
  const auto locked = details53::extract_details(obj);
  bool any_editable = false;
  for (const auto& r : locked.rows)
    any_editable = any_editable || r.editable;
  check(!any_editable, "locked object all read-only");
  obj.locked = false;

  // Edit validation: type, range, read-only, unknown.
  check(details53::validate_field_edit(reg, "Material",
                                       "Metallic", "0.75")
            .empty(),
        "edit metallic ok");
  check(contains(details53::validate_field_edit(
                     reg, "Material", "Metallic", "1.5"),
                 "DetailsFieldOutOfRange"),
        "edit metallic range named");
  check(contains(details53::validate_field_edit(
                     reg, "Material", "Metallic", "abc"),
                 "DetailsFieldTypeInvalid"),
        "edit metallic type named");
  check(contains(details53::validate_field_edit(
                     reg, "Camera", "FovYDegrees", "180"),
                 "DetailsFieldOutOfRange"),
        "edit fov exclusive bound");
  check(details53::validate_field_edit(reg, "Camera",
                                       "FovYDegrees", "179")
            .empty(),
        "edit fov ok");
  check(contains(details53::validate_field_edit(
                     reg, "Actor", "Id", "00"),
                 "DetailsFieldReadOnly"),
        "edit read-only named");
  check(contains(details53::validate_field_edit(
                     reg, "Actor", "Nope", "x"),
                 "DetailsUnknownField"),
        "edit unknown field named");
  check(contains(details53::validate_field_edit(
                     reg, "Actor", "Name", "New", true),
                 "DetailsObjectLocked"),
        "edit locked named");
  check(contains(details53::validate_field_edit(
                     reg, "Transform", "Location", "1,2"),
                 "DetailsFieldTypeInvalid"),
        "edit vec3 shape named");
  // Camera cross-field.
  std::vector<shell::PropertyRow> bad_rows = {
      {"Camera", "NearPlane", shell::PropertyType::Float,
       "10", true},
      {"Camera", "FarPlane", shell::PropertyType::Float, "5",
       true},
  };
  check(contains(details53::validate_extracted_rows(bad_rows),
                 "DetailsCameraPlanesInvalid"),
        "camera planes cross-field named");
}
}  // namespace

int main() {
  test_layout_ini();
  test_cjk_font();
  test_viewport_scene();
  test_details_extract();
  std::printf(
      "editor53 checks=%d fail=%d real_window=NOT_VERIFIED "
      "real_gpu=NOT_VERIFIED cjk_bundled=false\n",
      g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
