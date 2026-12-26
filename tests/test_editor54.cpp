// Fifty-fourth cut: editor step 4 data layers -- viewport
// software-Vulkan frame -> texture descriptor -> ImGui
// Image draw data (frame checksum/size/format validation,
// generation invalidation, real-GPU claim refused),
// Outliner selection -> Details refresh (single/multi
// common fields, stale selection/document named), Content
// Browser thumbnail placeholders (explicitly not real
// thumbnails), menu/toolbar action registry (duplicate
// id/shortcut named, enable conditions, execute gating).
// Own main, single TU, header-only. Real-window GUI /
// real GPU NOT_VERIFIED headless.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_editor54.cpp -o /tmp/t54editor
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "weftforge/editor/editor_actions54.h"
#include "weftforge/editor/editor_content_thumb54.h"
#include "weftforge/editor/editor_selection_details54.h"
#include "weftforge/editor/editor_viewport_panel54.h"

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

using namespace wf::editor;

viewport54::OffscreenFrame make_frame(std::uint64_t idx,
                                      std::uint32_t w = 1280,
                                      std::uint32_t h = 720) {
  viewport54::OffscreenFrame fr;
  fr.frame_index = idx;
  fr.width = w;
  fr.height = h;
  fr.format = viewport54::PixelFormat::Rgba8Unorm;
  fr.byte_size = viewport54::expected_byte_size(w, h, fr.format);
  fr.scene_name = "main";
  return fr;
}

void test_viewport_panel() {
  check(!viewport54::kRealGpuVerified &&
            !viewport54::kRealWindowVerified,
        "viewport54 not verified flags");
  check(viewport54::bytes_per_pixel(
            viewport54::PixelFormat::Rgba8Unorm) == 4 &&
            viewport54::bytes_per_pixel(
                viewport54::PixelFormat::Rgba16Float) == 8,
        "bytes per pixel");
  auto fr = make_frame(0);
  check(viewport54::validate_offscreen_frame(fr).empty(),
        "frame ok");
  // Pixel payload + checksum path.
  auto small = make_frame(0, 4, 2);
  small.pixels.assign(small.byte_size, 0x7f);
  small.checksum = viewport54::frame_checksum(small.pixels);
  small.has_checksum = true;
  check(viewport54::validate_offscreen_frame(small).empty(),
        "frame pixels+checksum ok");
  auto bad = small;
  bad.pixels[0] = 0x01;
  check(contains(viewport54::validate_offscreen_frame(bad),
                 "ViewportPanelChecksumMismatch"),
        "checksum mismatch named");
  bad = small;
  bad.pixels.pop_back();
  check(contains(viewport54::validate_offscreen_frame(bad),
                 "ViewportPanelPixelCountMismatch"),
        "pixel count mismatch named");
  bad = make_frame(0);
  bad.byte_size -= 4;
  check(contains(viewport54::validate_offscreen_frame(bad),
                 "ViewportPanelByteSizeMismatch"),
        "byte size mismatch named");
  bad = make_frame(0);
  bad.format = viewport54::PixelFormat::Rgba16Float;
  check(contains(viewport54::validate_offscreen_frame(bad),
                 "RGBA16_FLOAT"),
        "format in byte-size refusal");
  bad = make_frame(0, 0, 720);
  check(contains(viewport54::validate_offscreen_frame(bad),
                 "ViewportPanelBadDimensions"),
        "bad dimensions named");
  bad = make_frame(0);
  bad.scene_name.clear();
  check(contains(viewport54::validate_offscreen_frame(bad),
                 "ViewportPanelNoScene"),
        "no scene named");
  bad = make_frame(0);
  bad.real_gpu_claimed = true;
  check(contains(viewport54::validate_offscreen_frame(bad),
                 "ViewportPanelRealGpuNotVerified"),
        "real gpu claim refused");
  bad = make_frame(0);
  bad.backend = viewport53::ViewportBackend::RealGpu;
  check(contains(viewport54::validate_offscreen_frame(bad),
                 "software_vulkan_llvmpipe_only"),
        "real gpu backend refused llvmpipe only");

  viewport54::ViewportPanelTexture panel;
  const auto p0 = panel.present(make_frame(10));
  check(p0.ok() && p0.texture.valid(), "present first frame");
  check(p0.texture.backend_label ==
            "software_vulkan_llvmpipe",
        "descriptor llvmpipe labelled");
  check(!p0.texture.real_gpu_claimed, "descriptor no gpu claim");
  check(contains(viewport54::describe_descriptor(p0.texture),
                 "real_gpu=NOT_VERIFIED"),
        "describe honest");
  const auto p1 = panel.present(make_frame(11));
  check(p1.ok() && p1.texture.handle != p0.texture.handle,
        "present second frame new handle");
  check(contains(panel.present(make_frame(11)).error,
                 "ViewportPanelFrameDuplicate"),
        "duplicate frame named");
  check(contains(panel.present(make_frame(9)).error,
                 "ViewportPanelFrameRegression"),
        "regression named");
  check(contains(panel.present(make_frame(20)).error,
                 "ViewportPanelFrameGap"),
        "gap named");
  check(panel.presented_count() == 2,
        "rejects do not advance present count");
  // Extent change without invalidate refused.
  check(contains(panel.present(make_frame(12, 800, 600)).error,
                 "ViewportPanelExtentChangedWithoutInvalidate"),
        "extent change named");
  // Image draw: letterbox fit into a taller panel rect.
  const auto draw =
      panel.make_image_draw(p1.texture, {0, 0, 1280, 1080});
  check(draw.ok(), "image draw ok");
  check(std::abs(draw.display_rect.w - 1280.0f) < 0.01f &&
            std::abs(draw.display_rect.h - 720.0f) < 0.01f &&
            std::abs(draw.display_rect.y - 180.0f) < 0.01f,
        "image draw letterboxed centred");
  check(draw.flip_y && draw.uv1_x == 1.0f, "image draw uv/flip");
  check(contains(panel.make_image_draw(p1.texture,
                                       {0, 0, 0, 100})
                     .error,
                 "ViewportPanelBadPanelRect"),
        "bad panel rect named");
  // Invalidate (resize): old descriptors stale by name,
  // new extent accepted, sequence may restart.
  const std::uint64_t gen = panel.invalidate("resize");
  check(gen == p1.texture.generation + 1,
        "invalidate bumps generation");
  check(contains(panel.validate_descriptor(p1.texture),
                 "ViewportPanelStaleDescriptor"),
        "stale descriptor named");
  check(contains(panel.validate_descriptor(p1.texture),
                 "reason=resize"),
        "stale descriptor carries reason");
  check(!panel.make_image_draw(p1.texture, {0, 0, 800, 600})
             .ok(),
        "stale descriptor not drawable");
  const auto p2 = panel.present(make_frame(0, 800, 600));
  check(p2.ok() && p2.texture.width == 800,
        "present after invalidate new extent");
  check(panel.validate_descriptor(p2.texture).empty(),
        "fresh descriptor valid");
  viewport54::TextureDescriptor null_desc;
  check(contains(panel.validate_descriptor(null_desc),
                 "ViewportPanelNullTexture"),
        "null texture named");
  auto gpu_desc = p2.texture;
  gpu_desc.real_gpu_claimed = true;
  check(contains(panel.validate_descriptor(gpu_desc),
                 "ViewportPanelRealGpuNotVerified"),
        "descriptor gpu claim refused");
}

SceneObject make_obj(std::uint64_t low, const char* name,
                     bool camera = false) {
  SceneObject o;
  o.id = ObjectId{0xabc, low};
  o.name = name;
  o.transform.position = {1.0f, 2.0f, 3.0f};
  if (camera) {
    CameraComponent cam;
    cam.fov_y_degrees = 60.0f;
    cam.near_plane = 0.1f;
    cam.far_plane = 500.0f;
    o.components.camera = cam;
  }
  return o;
}

void test_selection_details() {
  std::map<ObjectId, SceneObject> objects;
  const SceneObject hero = make_obj(1, "Hero", true);
  const SceneObject rock = make_obj(2, "Rock");
  SceneObject twin = make_obj(3, "Hero", true);
  objects[hero.id] = hero;
  objects[rock.id] = rock;
  objects[twin.id] = twin;

  selection54::SelectionState sel;
  selection54::SelectionDetailsLink link;
  check(contains(link.check_current(sel, 1),
                 "DetailsNotRefreshed"),
        "unbound details named");
  // Empty selection refreshes to no rows.
  auto r = link.refresh(sel, objects, 1);
  check(r.ok() && r.rows.empty() && r.selected_count == 0,
        "empty selection no rows");
  check(link.check_current(sel, 1).empty(),
        "empty selection current");
  // Select hero: full field set incl. Camera rows.
  check(selection54::set_selection(sel, {hero.id}).empty(),
        "set selection ok");
  check(sel.version == 1, "selection version bumped");
  check(contains(link.check_current(sel, 1),
                 "DetailsStaleSelectionChanged"),
        "stale after selection change named");
  r = link.refresh(sel, objects, 1);
  check(r.ok() && r.primary_name == "Hero", "refresh hero");
  bool has_fov = false;
  for (const auto& row : r.rows)
    has_fov = has_fov || row.name == "FovYDegrees";
  check(has_fov, "hero details include camera fov");
  check(link.check_current(sel, 1).empty(), "hero current");
  // Same selection again: no version bump, still current.
  check(selection54::set_selection(sel, {hero.id}).empty() &&
            sel.version == 1,
        "unchanged selection no bump");
  // Document revision moves: stale by name until refresh.
  check(contains(link.check_current(sel, 2),
                 "DetailsStaleDocumentChanged"),
        "stale document revision named");
  r = link.refresh(sel, objects, 2);
  check(r.ok() && link.check_current(sel, 2).empty(),
        "refresh at new revision current");
  // Switch to rock: field set shrinks (no Camera rows).
  const std::size_t hero_rows = r.rows.size();
  check(selection54::set_selection(sel, {rock.id}).empty(),
        "select rock");
  r = link.refresh(sel, objects, 2);
  check(r.ok() && r.rows.size() < hero_rows,
        "rock field set smaller");
  bool rock_fov = false;
  for (const auto& row : r.rows)
    rock_fov = rock_fov || row.name == "FovYDegrees";
  check(!rock_fov, "rock has no camera rows");
  // Duplicate ids refused, selection unchanged.
  const std::uint64_t v = sel.version;
  check(contains(
            selection54::set_selection(sel, {rock.id, rock.id}),
            "SelectionDuplicateId"),
        "duplicate selection id named");
  check(sel.version == v && sel.size() == 1,
        "duplicate refusal leaves selection");
  // Multi-select hero+rock: common fields only, name mixed.
  check(selection54::set_selection(sel, {hero.id, rock.id})
            .empty(),
        "multi select");
  r = link.refresh(sel, objects, 2);
  check(r.ok() && r.selected_count == 2 && r.mixed_values,
        "multi refresh mixed");
  bool name_mixed = false, fov_present = false;
  for (const auto& row : r.rows) {
    if (row.category == "Actor" && row.name == "Name")
      name_mixed = row.value == selection54::kMixedValue &&
                   !row.editable;
    fov_present = fov_present || row.name == "FovYDegrees";
  }
  check(name_mixed, "multi name mixed read-only");
  check(!fov_present, "multi drops non-common camera field");
  // Multi-select identical twins: shared values not mixed
  // (Id still differs, so mixed overall stays true).
  check(selection54::set_selection(sel, {hero.id, twin.id})
            .empty(),
        "twin select");
  r = link.refresh(sel, objects, 2);
  bool twin_name_same = false, twin_fov = false;
  for (const auto& row : r.rows) {
    if (row.name == "Name")
      twin_name_same = row.value == "Hero";
    twin_fov = twin_fov || row.name == "FovYDegrees";
  }
  check(twin_name_same && twin_fov,
        "twins share name and camera fields");
  // Stale: selected object deleted from the snapshot.
  objects.erase(hero.id);
  r = link.refresh(sel, objects, 3);
  check(!r.ok() &&
            contains(r.error, "SelectionStaleObjectDeleted"),
        "deleted selected object named stale");
  check(link.rows().empty() && !link.bound(),
        "stale refresh drops rows");
  // Clear selection.
  check(selection54::clear_selection(sel).empty() &&
            sel.empty(),
        "clear selection");
  r = link.refresh(sel, objects, 3);
  check(r.ok() && r.rows.empty(), "cleared refresh empty");
  check(link.refresh_count() >= 5, "refresh count tracked");
}

void test_content_thumb() {
  check(!thumb54::kRealThumbnailRendererVerified,
        "thumb renderer not verified");
  shell::ContentEntry mesh{"meshes/hero_rock.glb",
                          shell::AssetKind2::Mesh, 12345, true};
  const auto t = thumb54::make_placeholder(mesh);
  check(!t.is_real_thumbnail, "placeholder not real");
  check(t.label == thumb54::kPlaceholderLabel,
        "placeholder label explicit");
  check(t.icon_id == "icon_mesh_cube", "mesh icon id");
  check(t.tile_w == thumb54::kThumbTilePx &&
            t.tile_h == thumb54::kThumbTilePx,
        "tile size default");
  check(t.initials == "HE", "initials from stem");
  check(thumb54::validate_placeholder(t).empty(),
        "placeholder validates");
  check(contains(thumb54::describe_placeholder(t),
                 "real_thumbnail=false"),
        "describe honest");
  // Deterministic hash; size change changes it.
  check(thumb54::make_placeholder(mesh).placeholder_hash ==
            t.placeholder_hash,
        "placeholder hash deterministic");
  shell::ContentEntry mesh2 = mesh;
  mesh2.size_bytes += 1;
  check(thumb54::make_placeholder(mesh2).placeholder_hash !=
            t.placeholder_hash,
        "hash tracks content size");
  // Every kind has a distinct icon.
  const shell::AssetKind2 kinds[] = {
      shell::AssetKind2::Mesh, shell::AssetKind2::Material,
      shell::AssetKind2::Texture, shell::AssetKind2::Script,
      shell::AssetKind2::Scene, shell::AssetKind2::Audio,
      shell::AssetKind2::Other};
  bool icons_distinct = true;
  for (int i = 0; i < 7; ++i)
    for (int j = i + 1; j < 7; ++j)
      icons_distinct = icons_distinct &&
          std::string(thumb54::kind_icon_id(kinds[i])) !=
              thumb54::kind_icon_id(kinds[j]);
  check(icons_distinct, "kind icons distinct");
  // Refusals.
  auto bad = t;
  bad.is_real_thumbnail = true;
  check(contains(thumb54::validate_placeholder(bad),
                 "ThumbRealThumbnailNotVerified"),
        "real thumbnail claim refused");
  bad = t;
  bad.label = "thumbnail";
  check(contains(thumb54::validate_placeholder(bad),
                 "ThumbPlaceholderLabelMissing"),
        "missing placeholder label named");
  bad = thumb54::make_placeholder(mesh, 16);
  check(contains(thumb54::validate_placeholder(bad),
                 "ThumbPlaceholderBadTileSize"),
        "bad tile size named");
  bad = t;
  bad.icon_id = "icon_texture_image";
  check(contains(thumb54::validate_placeholder(bad),
                 "ThumbPlaceholderIconMismatch"),
        "icon mismatch named");
  shell::ContentEntry escape{"../outside.png",
                             shell::AssetKind2::Texture, 1,
                             false};
  check(contains(thumb54::validate_placeholder(
                     thumb54::make_placeholder(escape)),
                 "ThumbPlaceholderPathNotRelative"),
        "escape path named");
  // Batch: sorted, duplicate refused.
  std::vector<shell::ContentEntry> entries = {
      {"textures/wood.png", shell::AssetKind2::Texture, 10,
       true},
      {"meshes/hero_rock.glb", shell::AssetKind2::Mesh, 20,
       true},
      {"scripts/ai.aicl", shell::AssetKind2::Script, 30,
       true},
  };
  const auto batch = thumb54::make_placeholder_batch(entries);
  check(batch.ok() && batch.tiles.size() == 3, "batch ok");
  check(batch.tiles[0].path == "meshes/hero_rock.glb" &&
            batch.tiles[2].path == "textures/wood.png",
        "batch path sorted");
  entries.push_back(entries[0]);
  const auto dup = thumb54::make_placeholder_batch(entries);
  check(!dup.ok() &&
            contains(dup.error,
                     "ThumbPlaceholderDuplicatePath"),
        "batch duplicate path named");
  check(thumb54::file_initials("a/b/9lives.wav") == "9L",
        "initials alnum");
  check(thumb54::file_initials("x/.hidden") == "?",
        "initials fallback");
}

void test_actions() {
  check(actions54::validate_shortcut("").empty(),
        "empty shortcut ok");
  check(actions54::validate_shortcut("Ctrl+S").empty(),
        "ctrl shortcut ok");
  check(actions54::validate_shortcut("Ctrl+Shift+Z").empty(),
        "ctrl shift shortcut ok");
  check(actions54::validate_shortcut("F5").empty(),
        "f-key shortcut ok");
  check(actions54::validate_shortcut("Shift+F5").empty(),
        "shift f-key ok");
  check(contains(actions54::validate_shortcut("Ctrl+"),
                 "ActionShortcutMalformed"),
        "trailing plus malformed");
  check(contains(actions54::validate_shortcut("ctrl+s"),
                 "ActionShortcutMalformed"),
        "lowercase malformed");
  check(contains(actions54::validate_shortcut("Ctrl+S+X"),
                 "ActionShortcutMalformed"),
        "double key malformed");
  check(contains(actions54::validate_shortcut("F13"),
                 "ActionShortcutMalformed"),
        "f13 malformed");

  actions54::ActionRegistry reg;
  check(actions54::register_builtin_actions(reg).empty(),
        "builtins register");
  check(reg.size() == 9, "builtin count");
  check(reg.find("play") != nullptr &&
            reg.find("save_layout") != nullptr &&
            reg.find("stop") != nullptr,
        "play/stop/save-layout present");
  check(reg.toolbar_actions().size() == 6, "toolbar subset");
  check(reg.find_by_shortcut("F5") != nullptr &&
            reg.find_by_shortcut("F5")->id == "play",
        "shortcut lookup play");
  check(reg.find_by_shortcut("") == nullptr,
        "empty shortcut no lookup");
  // Duplicate id / shortcut named, registry unchanged.
  actions54::ActionDesc dup;
  dup.id = "play";
  dup.label = "Play Again";
  check(contains(reg.register_action(dup),
                 "ActionDuplicateId"),
        "duplicate id named");
  dup.id = "play2";
  dup.shortcut = "F5";
  check(contains(reg.register_action(dup),
                 "ActionDuplicateShortcut"),
        "duplicate shortcut named");
  check(contains(reg.register_action(dup), "held_by=play"),
        "duplicate shortcut names holder");
  check(reg.size() == 9, "refusals leave registry unchanged");
  actions54::ActionDesc empty;
  check(contains(reg.register_action(empty), "ActionIdEmpty"),
        "empty id named");
  empty.id = "x";
  check(contains(reg.register_action(empty),
                 "ActionLabelEmpty"),
        "empty label named");
  empty.label = "X";
  empty.shortcut = "bogus";
  check(contains(reg.register_action(empty),
                 "ActionShortcutMalformed"),
        "malformed shortcut named at register");

  // Enable conditions + execute gating.
  actions54::ActionContext ctx;
  ctx.has_document = true;
  check(reg.is_enabled("play", ctx), "play enabled in edit");
  check(!reg.is_enabled("stop", ctx), "stop disabled in edit");
  check(reg.is_enabled("save_layout", ctx),
        "save layout enabled in edit");
  check(!reg.is_enabled("save_scene", ctx),
        "save scene disabled when clean");
  ctx.document_dirty = true;
  check(reg.is_enabled("save_scene", ctx),
        "save scene enabled when dirty");
  check(!reg.is_enabled("delete_selection", ctx),
        "delete disabled without selection");
  ctx.has_selection = true;
  check(reg.is_enabled("delete_selection", ctx),
        "delete enabled with selection");
  ctx.selection_locked = true;
  check(!reg.is_enabled("delete_selection", ctx),
        "delete disabled when locked");
  ctx.selection_locked = false;
  // Unbound / unknown / disabled execution.
  check(contains(reg.execute("play", ctx), "ActionUnbound"),
        "unbound execute named");
  check(contains(reg.execute("nope", ctx), "ActionUnknown"),
        "unknown execute named");
  check(contains(reg.execute("stop", ctx), "ActionDisabled"),
        "disabled execute named");
  check(contains(reg.execute("stop", ctx),
                 "requires=playing_only"),
        "disabled names condition");
  check(contains(reg.execute_shortcut("Ctrl+Q", ctx),
                 "ActionShortcutUnbound"),
        "unbound shortcut named");
  check(contains(reg.bind("nope", nullptr), "ActionUnknown"),
        "bind unknown named");
  // Bound play flips context via callback capture.
  int plays = 0;
  check(reg.bind("play",
                 [&plays](const actions54::ActionContext&) {
                   ++plays;
                   return std::string();
                 })
            .empty(),
        "bind play");
  check(reg.execute("play", ctx).empty() && plays == 1,
        "execute play runs callback");
  check(reg.execute_shortcut("F5", ctx).empty() && plays == 2,
        "shortcut executes play");
  // Callback error propagates.
  check(reg.bind("save_layout",
                 [](const actions54::ActionContext&) {
                   return std::string(
                       "LayoutIniVersionMismatch:found=2");
                 })
            .empty(),
        "bind save layout");
  check(contains(reg.execute("save_layout", ctx),
                 "LayoutIniVersionMismatch"),
        "callback error propagates");
  // Playing: play/save-layout off, stop/pause on.
  ctx.play = shell::PlayMode::PlayInEditor;
  check(!reg.is_enabled("play", ctx) &&
            reg.is_enabled("stop", ctx) &&
            reg.is_enabled("pause", ctx) &&
            !reg.is_enabled("save_layout", ctx),
        "playing enable set");
  check(contains(reg.execute("play", ctx),
                 "requires=edit_mode_only"),
        "play disabled while playing named");
  ctx.play = shell::PlayMode::Paused;
  check(reg.is_enabled("stop", ctx) &&
            !reg.is_enabled("play", ctx),
        "paused enable set");
}
}  // namespace

int main() {
  test_viewport_panel();
  test_selection_details();
  test_content_thumb();
  test_actions();
  std::printf(
      "editor54 checks=%d fail=%d real_window=NOT_VERIFIED "
      "real_gpu=NOT_VERIFIED real_thumbnail=false\n",
      g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
